/* SPDX-License-Identifier: GPL-3.0-only */
/* Independent VMU adapter. Layout and block API follow upstream
 * KallistiOS fcfa7d869471591ca1c777543261a7bfea7cb726 dc/vmufs.h and
 * dc/maple/vmu.h. Restore uses upstream's locked low-level filesystem APIs.
 * A .vms contains the complete, block-padded file payload; .dir is the original
 * 32-byte directory entry, NOT a VMI file. These are not whole-card images. */
#include "kui/apps.h"
#include "kui/destination.h"
#include "kui/vmu_read_bounded.h"
#include "kui/vmu_import.h"
#include "kui/vmu_import_match.h"
#include "kui/clock.h"
#include "kui/hash.h"
#include "kui/media.h"
#include "kui/numbered_folder.h"
#include "kui/vmu_collection.h"
#include "kui/vmu_library.h"
#include "kui/vmu_image_subset.h"
#include "kui/vmu_save_snapshot.h"
#include "kui/vmu_description.h"
#include "kui/japanese_text.h"
#include "platform.h"
#include "vmu_sd_pin.h"
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BLOCK_BYTES 512u
#define IMAGE_BYTES (256u*BLOCK_BYTES)
#define DIR_BLOCKS_MAX 16u
#define FILES_MAX (DIR_BLOCKS_MAX*16u)
#define BACKUP_ROOT "/KUI/backups/vmu"

struct snapshot {
    uint8_t root[BLOCK_BYTES],fat[BLOCK_BYTES],directory[DIR_BLOCKS_MAX*BLOCK_BYTES];
    uint16_t entries[FILES_MAX];
    unsigned directory_blocks,directory_start,user_blocks,count,free_blocks;
    uint32_t fingerprint;
};
_Static_assert(offsetof(struct snapshot,fat)==BLOCK_BYTES,"VMU snapshot FAT offset");
_Static_assert(offsetof(struct snapshot,directory)==2*BLOCK_BYTES,"VMU snapshot directory offset");
struct session {
    struct kui_vmu_view *out;
    kui_log_fn log;
    kui_cancel_fn cancel;
    kui_app_progress_fn progress;
    maple_device_t *device;
    unsigned port,unit;
    bool sd_source; /* Image extraction never probes or writes a physical VMU. */
};
/* Only the existing I/O worker calls this module. Remember the view the user
 * selected, so a changed VMU cannot silently turn a selected row into another
 * save. A card with identical metadata is indistinguishable at the Maple API. */
static struct { maple_device_t *device;uint32_t fingerprint;unsigned page;bool valid; } listed[8];
/* There is only one confirmation dialog. Consume its authority before doing
 * any I/O, even for a rejected attempt. A refresh or newer physical preview
 * supersedes an earlier one, including previews of a different operation. */
enum physical_action { PREVIEW_NONE,PREVIEW_RESTORE,PREVIEW_MANAGED,PREVIEW_BULK };
static enum physical_action pending_preview;
static bool consume_preview(enum physical_action action) {
    bool matches=pending_preview==action;
    pending_preview=PREVIEW_NONE;
    return matches;
}
static struct {
    char path[KUI_VMU_BACKUP_PATH_CAP];
    maple_device_t *device;
    uint32_t fingerprint,proof_crc;
    struct vmu_sd_pin sd;
    unsigned slot;
} restore_preview;
static struct {
    maple_device_t *source_device,*destination_device;
    uint32_t source_fingerprint,destination_fingerprint,payload_crc;
    unsigned source_slot,destination_slot,page,selected;
    bool copy;
} managed_preview;

static uint16_t le16(const uint8_t *p) {return (uint16_t)(p[0]|((unsigned)p[1]<<8));}
static uint32_t le32(const uint8_t *p) {return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(uint8_t *p,uint32_t n) {for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(n>>(i*8));}
static void quiet_log(const char *format,...) {(void)format;}
static void status(struct session *s,const char *format,...) {
    va_list args;va_start(args,format);
    vsnprintf(s->out->status.message,sizeof(s->out->status.message),format,args);
    va_end(args);
    if(s->progress) s->progress(&s->out->status);
}
static bool fail(struct session *s,const char *message) {
    ++s->out->status.errors;status(s,"%s",message);
    if(s->log) s->log("VMU: %s",message);
    return false;
}
static bool cancelled(struct session *s) {
    if(s->cancel && s->cancel()) {
        s->out->status.stopped=true;status(s,"Stopped; existing saves and backups are preserved");
        return true;
    }
    return false;
}
/* Each operation owns its FatFs mount. Nested import/archive helpers use
 * the caller's volume and never acquire or release the device themselves. */
struct vmu_volume {
    struct kui_storage_session storage;
    FATFS fs;
};
static bool vmu_volume_open(struct session *s,struct vmu_volume *v,bool writable) {
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    const char *problem=kui_storage_session_open(&v->storage,writable);
    if(problem) {
        if(kui_storage_session_stopped(problem) && cancelled(s)) return false;
        return fail(s,problem);
    }
#if KUI_SCI2_NATIVE_GUI
    if(writable && v->storage.sci2) kui_sci2_guard_vmu_writes();
#endif
    if(!kui_mount(&v->fs,s->log)) return fail(s,"Cannot mount SD card for VMU Manager");
    return !cancelled(s);
}
static bool vmu_volume_close(struct session *s,struct vmu_volume *v) {
    const char *problem=kui_storage_session_close(&v->storage);
    if(!problem) return true;
    /* A release error overrides Stop or a provisional success. */
    s->out->status.stopped=false;
    s->out->status.passed=false;
    s->out->backup_path[0]=0;
    return fail(s,problem);
}
static bool same_device(struct session *s) {
    maple_device_t *now=maple_enum_dev((int)s->port,(int)s->unit);
    /* Maple frames use the address on the returned object. A stale object
     * must never redirect a read or a write into another occupied slot. */
    if(now!=s->device || !now || !now->valid || !(now->info.functions&MAPLE_FUNC_MEMCARD) ||
       now->port!=(int)s->port || now->unit!=(int)s->unit)
        return fail(s,"VMU removed or changed; refresh the list");
    return true;
}
static bool read_failure(struct session *s,unsigned block,unsigned attempt,const char *reason) {
    char message[128];
    snprintf(message,sizeof(message),"VMU block %u: %s (read %u)",block,reason,attempt);
    return fail(s,message);
}
/* Healthy blocks retain the two-read fast path. Once complete replies differ,
 * require three consecutive whole-block matches, within eight total reads.
 * Every sample has fresh, alternating poison and its own canary. This never
 * combines bytes from different replies or retries a transport refusal. */
static bool read_block(struct session *s,unsigned block,uint8_t out[BLOCK_BYTES]) {
    _Alignas(32) uint8_t samples[2][1024];
    if(block>=256) return fail(s,"Invalid VMU block address");
    unsigned consecutive=0u;bool recovery=false;
    for(unsigned attempt=0u;attempt<8u;attempt++) {
        uint8_t *sample=samples[attempt&1u],*previous=samples[(attempt+1u)&1u];
        uint8_t poison=(attempt&1u)?0x5au:0xa5u;
        if(cancelled(s) || !same_device(s)) return false;
        memset(sample,poison,sizeof(samples[0]));
        int result=kui_vmu_read_bounded(s->device,(uint16_t)block,sample);
        if(result!=0) {
            s->log("VMU block %u read %u/8 rejected by transport: %d",block,attempt+1u,result);
            const struct kui_vmu_read_bounded_diagnostic *d=kui_vmu_read_bounded_last();
            if(d) {
                s->log("VMU bounded reader: block %" PRIu32 " stage %" PRIu32 " result %d wait %d response %d words %" PRIu32,
                    d->block,d->stage,d->result,d->wait_result,d->response,d->data_len);
                s->log("VMU bounded fields: function %08" PRIx32 "/%08" PRIx32 " location %08" PRIx32 "/%08" PRIx32,
                    d->actual_function,d->expected_function,d->actual_location,d->expected_location);
                s->log("VMU bounded CRC32: raw-before %08" PRIx32 " raw-after %08" PRIx32 " private-copy %08" PRIx32,
                    d->raw_crc_before,d->raw_crc_after,d->copy_crc);
            }
            return read_failure(s,block,attempt+1u,"read failed");
        }
        if(cancelled(s) || !same_device(s)) return false;
        uint8_t previous_poison=(attempt&1u)?0xa5u:0x5au;
        for(unsigned i=BLOCK_BYTES;i<sizeof(samples[0]);i++)
            if(sample[i]!=poison || (attempt && previous[i]!=previous_poison))
                return read_failure(s,block,attempt+1u,"oversized reply");
        if(attempt && memcmp(previous,sample,BLOCK_BYTES)) {
            unsigned difference=0u;
            while(difference<BLOCK_BYTES && previous[difference]==sample[difference]) ++difference;
            s->log("VMU block %u read %u/8 changed: CRC32 %08" PRIx32 " -> %08" PRIx32
                "; first byte %u: %02x -> %02x",block,attempt+1u,
                kui_crc32(0u,previous,BLOCK_BYTES),kui_crc32(0u,sample,BLOCK_BYTES),
                difference,(unsigned)previous[difference],(unsigned)sample[difference]);
            recovery=true;consecutive=1u;
        } else ++consecutive;
        if(consecutive>=(recovery?3u:2u)) {
            if(recovery) s->log("VMU block %u recovered at read %u/8: three consecutive replies; CRC32 %08" PRIx32,
                block,attempt+1u,kui_crc32(0u,sample,BLOCK_BYTES));
            memcpy(out,sample,BLOCK_BYTES);return true;
        }
    }
    return read_failure(s,block,8u,"unstable; three consecutive replies required");
}
static bool snapshot_layout(struct session *s,struct snapshot *snap) {
    for(unsigned i=0;i<16;i++) if(snap->root[i]!=0x55) return fail(s,"VMU is unformatted or its root is damaged");
    unsigned fat=le16(snap->root+70),fat_blocks=le16(snap->root+72);
    snap->directory_start=le16(snap->root+74);snap->directory_blocks=le16(snap->root+76);
    snap->user_blocks=le16(snap->root+80);
    if(fat_blocks!=1 || fat>=255 || !snap->directory_blocks || snap->directory_blocks>DIR_BLOCKS_MAX ||
       snap->directory_start>=255 || snap->directory_blocks>snap->directory_start+1 ||
       !snap->user_blocks || snap->user_blocks>255 || fat<snap->user_blocks ||
       snap->directory_start+1-snap->directory_blocks<snap->user_blocks ||
       (fat<=snap->directory_start && fat>=snap->directory_start+1-snap->directory_blocks))
        return fail(s,"Unsupported or damaged VMU filesystem layout");
    return true;
}
static bool validate_snapshot(struct session *s,struct snapshot *snap) {
    bool used[256]={false};
    bool game_seen=false;
    for(unsigned i=0;i<snap->user_blocks;i++) if(le16(snap->fat+i*2)==0xfffc) ++snap->free_blocks;
    for(unsigned i=0;i<snap->directory_blocks*16;i++) {
        const uint8_t *entry=snap->directory+i*32;
        if(entry[28]) return fail(s,"VMU directory contains an invalid dirty flag");
        if(!entry[0]) continue;
        unsigned blocks=le16(entry+24),at=le16(entry+2);
        if((entry[0]!=0x33 && entry[0]!=0xcc) || !blocks || blocks>snap->user_blocks || le16(entry+26)>=blocks)
            return fail(s,"Unsupported or damaged VMU directory entry");
        if(entry[0]==0xcc) {
            if(game_seen || at) return fail(s,"VMU mini-game must be the only game and start at block 0");
            game_seen=true;
        }
        for(unsigned n=0;n<blocks;n++) {
            if(at>=snap->user_blocks || used[at]) return fail(s,"VMU file chain is out of range, cyclic, or shared");
            if(entry[0]==0xcc && at!=n) return fail(s,"VMU mini-game allocation is not contiguous from block 0");
            used[at]=true;unsigned next=le16(snap->fat+at*2);
            if(n+1==blocks) {
                if(next!=0xfffa) return fail(s,"VMU file length disagrees with its allocation chain");
            } else at=next;
        }
        snap->entries[snap->count++]=(uint16_t)i;
    }
    snap->fingerprint=kui_crc32(0,snap->root,sizeof(snap->root));
    snap->fingerprint=kui_crc32(snap->fingerprint,snap->fat,sizeof(snap->fat));
    snap->fingerprint=kui_crc32(snap->fingerprint,snap->directory,snap->directory_blocks*BLOCK_BYTES);
    return true;
}
static bool read_snapshot(struct session *s,struct snapshot *snap) {
    memset(snap,0,sizeof(*snap));
    if(!read_block(s,255,snap->root) || !snapshot_layout(s,snap)) return false;
    if(!read_block(s,le16(snap->root+70),snap->fat)) return false;
    for(unsigned i=0;i<snap->directory_blocks;i++)
        if(!read_block(s,snap->directory_start-i,snap->directory+i*BLOCK_BYTES)) return false;
    return validate_snapshot(s,snap);
}
static bool locked_snapshot(struct session *s,struct snapshot *snap) {
    if(vmufs_mutex_lock()!=0) return fail(s,"Cannot lock VMU reader");
    bool ok=read_snapshot(s,snap);
    if(vmufs_mutex_unlock()!=0) return fail(s,"Cannot unlock VMU reader");
    return ok;
}
static void display_name(char out[16],const uint8_t *entry) {
    unsigned length=12;
    while(length && (!entry[4+length-1] || entry[4+length-1]==' ')) --length;
    for(unsigned i=0;i<length;i++) out[i]=entry[i+4]>=32 && entry[i+4]<127?(char)entry[i+4]:'_';
    out[length]=0;if(!length) strcpy(out,"Unnamed save");
}
static void filename(char out[32],const uint8_t *entry,unsigned index) {
    char name[16];display_name(name,entry);
    for(unsigned i=0;name[i];i++) {
        unsigned char c=(unsigned char)name[i];
        if(!((c>='a'&&c<='z') || (c>='A'&&c<='Z') || (c>='0'&&c<='9') || c=='-' || c=='_')) name[i]='_';
    }
    snprintf(out,32,"%03u_%s",index+1,name);
}
static void fill_view(struct session *s,const struct snapshot *snap,unsigned page) {
    struct kui_vmu_view *out=s->out;
    out->total=snap->count;out->free_blocks=snap->free_blocks;
    unsigned pages=(snap->count+KUI_VMU_ROWS-1)/KUI_VMU_ROWS;
    out->page=pages && page<pages?page:0;
    unsigned start=out->page*KUI_VMU_ROWS;
    for(unsigned i=start;i<snap->count && out->count<KUI_VMU_ROWS;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        struct kui_vmu_entry *row=&out->entries[out->count++];
        display_name(row->name,entry);
        kui_sjis_to_utf8(row->display_name,sizeof(row->display_name),entry+4,12u);
        row->bytes=(uint32_t)le16(entry+24)*BLOCK_BYTES;
    }
}
/* The header offset is a logical file-block offset, including for fragmented
 * allocations and VMU mini-games. Never mistake it for a physical address. */
static bool description_location(const struct snapshot *snap,const uint8_t *entry,
                                 unsigned *block,size_t *package_bytes) {
    unsigned count=le16(entry+24),offset=le16(entry+26),at=le16(entry+2);
    bool visited[256]={false};
    if(!count || count>snap->user_blocks || offset>=count) return false;
    for(unsigned n=0;n<=offset;n++) {
        if(at>=snap->user_blocks || visited[at]) return false;
        visited[at]=true;
        if(n<offset) at=le16(snap->fat+at*2);
    }
    *block=at;*package_bytes=(size_t)(count-offset)*BLOCK_BYTES;return true;
}
static void describe_row(struct kui_vmu_entry *row,const uint8_t header[BLOCK_BYTES],
                         size_t package_bytes) {
    struct kui_vmu_description description;
    if(kui_vmu_description_parse(header,BLOCK_BYTES,package_bytes,&description)) {
        memcpy(row->description,description.description,sizeof(row->description));
        memcpy(row->app_id,description.app_id,sizeof(row->app_id));
    }
}
/* Optional display metadata has an isolated status: failure to read one header
 * leaves its filename usable and cannot invalidate the checked directory list
 * or change its action result/fingerprint. read_block still applies bounded,
 * repeated reads and device-identity checks under the normal VMU mutex. */
static void physical_descriptions(struct session *s,const struct snapshot *snap) {
    struct kui_vmu_view optional_out={0};struct session optional=*s;
    optional.out=&optional_out;optional.progress=NULL;optional.cancel=NULL;optional.log=quiet_log;
    if(vmufs_mutex_lock()!=0) {s->log("VMU: optional save descriptions unavailable");return;}
    for(unsigned i=0;i<s->out->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[s->out->page*KUI_VMU_ROWS+i]*32;
        unsigned block;size_t package_bytes;uint8_t header[BLOCK_BYTES];
        if(description_location(snap,entry,&block,&package_bytes) && read_block(&optional,block,header))
            describe_row(&s->out->entries[i],header,package_bytes);
        else s->log("VMU: optional save description unavailable for %s",s->out->entries[i].name);
    }
    if(vmufs_mutex_unlock()!=0) s->log("VMU: optional description reader unlock failed");
}
static void image_descriptions(struct session *s,const struct snapshot *snap,const uint8_t *data) {
    for(unsigned i=0;i<s->out->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[s->out->page*KUI_VMU_ROWS+i]*32;
        unsigned block;size_t package_bytes;
        if(description_location(snap,entry,&block,&package_bytes))
            describe_row(&s->out->entries[i],data+block*BLOCK_BYTES,package_bytes);
    }
}
static bool snapshots_equal(const struct snapshot *a,const struct snapshot *b) {
    return a->directory_blocks==b->directory_blocks && !memcmp(a->root,b->root,BLOCK_BYTES) &&
        !memcmp(a->fat,b->fat,BLOCK_BYTES) &&
        !memcmp(a->directory,b->directory,a->directory_blocks*BLOCK_BYTES);
}
static bool check_snapshot(struct session *s,const struct snapshot *original,struct snapshot *check) {
    if(!locked_snapshot(s,check)) return false;
    if(!snapshots_equal(check,original))
        return fail(s,"VMU contents changed; operation stopped, refresh the list");
    return true;
}
static bool read_save(struct session *s,const struct snapshot *snap,const uint8_t *entry,uint8_t *data) {
    if(vmufs_mutex_lock()!=0) return fail(s,"Cannot lock VMU reader");
    unsigned at=le16(entry+2),blocks=le16(entry+24);bool ok=true;
    for(unsigned n=0;n<blocks;n++) {
        if(!read_block(s,at,data+n*BLOCK_BYTES)) {
            char name[16];display_name(name,entry);
            s->log("VMU allocated save %s refused at block %u (%u/%u)",name,at,n+1u,blocks);
            ok=false;break;
        }
        at=le16(snap->fat+at*2);
    }
    if(vmufs_mutex_unlock()!=0) return fail(s,"Cannot unlock VMU reader");
    return ok;
}
/* Byte comparisons are mandatory when publishing or about to modify a VMU.
 * Only a subsequent archive-wide pass can omit bytes: it checks the pinned
 * CRC and length again after releasing the payload of each earlier file. */
static bool verify_file(struct session *s,const char *path,const uint8_t *bytes,size_t length,uint32_t expected) {
    FIL file;FRESULT r=f_open(&file,path,FA_READ);
    if(r!=FR_OK) return fail(s,"Cannot reopen SD backup for verification");
    bool ok=f_size(&file)==length;
    if(!ok) fail(s,"SD backup verification length mismatch");
    uint8_t buffer[4096];uint32_t crc=0;size_t at=0;
    while(ok && at<length) {
        if(cancelled(s) || (!s->sd_source && !same_device(s))) {ok=false;break;}
        UINT count=(UINT)(length-at>sizeof(buffer)?sizeof(buffer):length-at),got=0;
        r=f_read(&file,buffer,count,&got);
        if(r!=FR_OK || got!=count || (bytes && memcmp(buffer,bytes+at,count))) {
            ok=fail(s,"SD backup verification read failed or bytes differ");break;
        }
        crc=kui_crc32(crc,buffer,count);at+=count;
    }
    if(f_close(&file)!=FR_OK) ok=fail(s,"SD verification close failed");
    if(ok && crc!=expected) ok=fail(s,"SD backup CRC32 mismatch");
    return ok;
}
/* Publish only after sync, close, reopen, exact length and every-byte/CRC
 * comparison. Then read the final name again before reporting success.
 * CREATE_NEW and rename prevent overwriting any existing backup. */
static bool save_file(struct session *s,const char *path,const uint8_t *bytes,size_t length) {
    char part[KUI_DEST_PATH_CAP];int n=snprintf(part,sizeof(part),"%s.part",path);
    if(n<0 || n>=(int)sizeof(part)) return fail(s,"VMU backup path is too long");
    if(cancelled(s) || (!s->sd_source && !same_device(s))) return false;
    uint32_t crc=kui_crc32(0,bytes,length);
    FIL file;FRESULT r=f_open(&file,part,FA_WRITE|FA_CREATE_NEW);
    if(r!=FR_OK) return fail(s,"Cannot create new SD backup file");
    bool ok=true;size_t at=0;
    while(at<length) {
        if(cancelled(s) || (!s->sd_source && !same_device(s))) {ok=false;break;}
        UINT count=(UINT)(length-at>4096?4096:length-at),written=0;
        r=f_write(&file,bytes+at,count,&written);
        if(r!=FR_OK || written!=count) {ok=fail(s,"SD backup write failed or card is full");break;}
        at+=written;
    }
    if(ok && f_sync(&file)!=FR_OK) ok=fail(s,"SD backup sync failed");
    if(f_close(&file)!=FR_OK) ok=fail(s,"SD backup close failed");
    if(!ok) return false;
    if(!verify_file(s,part,bytes,length,crc) || cancelled(s) || (!s->sd_source && !same_device(s))) return false;
    if(f_rename(part,path)!=FR_OK) return fail(s,"Cannot publish verified backup file");
    if(!verify_file(s,path,bytes,length,crc)) return false;
    if(s->log) s->log("VMU backup verified %s bytes=%u CRC32=%08" PRIx32,path+2,(unsigned)length,crc);
    return true;
}
static void save_proof(uint8_t proof[32],const uint8_t entry[32],uint32_t payload_crc) {
    memset(proof,0,32);memcpy(proof,"KUIVMU1",7);
    put32(proof+8,(uint32_t)le16(entry+24)*BLOCK_BYTES);put32(proof+12,kui_crc32(0,entry,32));
    put32(proof+16,payload_crc);put32(proof+28,kui_crc32(0,proof,28));
}
static bool publish_save(struct session *s,const char *folder,const uint8_t entry[32],
                         const uint8_t *data,unsigned index) {
    char base[32],path[KUI_DEST_PATH_CAP];filename(base,entry,index);
    uint32_t length=(uint32_t)le16(entry+24)*BLOCK_BYTES;
    snprintf(path,sizeof(path),"%s/%s.dir",folder,base);
    if(!save_file(s,path,entry,32)) return false;
    snprintf(path,sizeof(path),"%s/%s.vms",folder,base);
    if(!save_file(s,path,data,length)) return false;
    if(strlen(path)>=sizeof(s->out->backup_path)) return fail(s,"Managed backup path is too long");
    char backup[KUI_VMU_BACKUP_PATH_CAP];strcpy(backup,path);
    uint8_t proof[32];save_proof(proof,entry,kui_crc32(0,data,length));
    snprintf(path,sizeof(path),"%s/%s.crc",folder,base);
    if(!save_file(s,path,proof,sizeof(proof))) return false;
    strcpy(s->out->backup_path,backup);return true;
}
/* Preserve unusual but readable source metadata in archival copies even if
 * a managed physical restore would refuse it. Every file was already read
 * back byte-for-byte. Reopen the entire set after later directory updates. */
static bool verify_exports(struct session *s,const char *folder,const struct snapshot *snap,
                           unsigned first,unsigned end,const uint32_t *crc) {
    for(unsigned i=first;i<end;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        char base[32],path[KUI_DEST_PATH_CAP];filename(base,entry,i);
        uint8_t proof[32];save_proof(proof,entry,crc[i]);
        snprintf(path,sizeof(path),"%s/%s.dir",folder,base);
        if(!verify_file(s,path,entry,32,le32(proof+12))) return false;
        snprintf(path,sizeof(path),"%s/%s.crc",folder,base);
        if(!verify_file(s,path,proof,32,kui_crc32(0,proof,32))) return false;
        snprintf(path,sizeof(path),"%s/%s.vms",folder,base);
        if(!verify_file(s,path,NULL,le32(proof+8),crc[i])) return false;
    }
    return true;
}
static bool verify_card_files(struct session *s,const char *path,const char *sidecar,
                              const uint8_t *data,const uint8_t proof[32]) {
    return verify_file(s,sidecar,proof,32,kui_crc32(0,proof,32)) &&
           verify_file(s,path,data,IMAGE_BYTES,le32(proof+12));
}
static bool new_folder_for(struct session *s,char folder[KUI_DEST_JOB_CAP],char letter,char unit) {
    if(!kui_destination_mkdirs(BACKUP_ROOT,s->log)) return fail(s,"Cannot create VMU backup directory");
    uint8_t used[KUI_NUMBERED_FOLDER_BYTES];const char prefix[4]={letter,unit,'-',0};
    kui_numbered_folder_mark("0:" BACKUP_ROOT,prefix,used,s->cancel);
    for(unsigned i=1;i<=KUI_NUMBERED_FOLDER_MAX;i++) {
        if(cancelled(s)) return false;
        if(kui_numbered_folder_used(used,i)) continue;
        snprintf(folder,KUI_DEST_JOB_CAP,"0:%s/%c%c-%04u",BACKUP_ROOT,letter,unit,i);
        FRESULT r=f_mkdir(folder);
        if(r==FR_OK) return true;
        if(r!=FR_EXIST) return fail(s,"Cannot create a new VMU backup folder");
    }
    return fail(s,"VMU backup folder numbers are exhausted");
}
static bool new_folder(struct session *s,char folder[KUI_DEST_JOB_CAP]) {
    return new_folder_for(s,folder,(char)('A'+s->port),(char)('0'+s->unit));
}
/* A complete raw image includes unallocated and system blocks. Two full scans
 * must agree, in addition to the transport's immediate per-block rereads. */
static bool capture_image(struct session *s,uint8_t *data,bool compare) {
    if(vmufs_mutex_lock()!=0) return fail(s,"Cannot lock VMU image reader");
    bool ok=true;uint8_t block[BLOCK_BYTES];
    for(unsigned i=0;i<256;i++) {
        if(!read_block(s,i,compare?block:data+i*BLOCK_BYTES)) {
            s->log("VMU full-card raw capture pass %u refused at block %u",compare?2u:1u,i);
            ok=false;break;
        }
        if(compare && memcmp(block,data+i*BLOCK_BYTES,BLOCK_BYTES)) {
            char message[128];snprintf(message,sizeof(message),"VMU full-card block %u changed between captures; refresh and retry",i);
            ok=fail(s,message);break;
        }
    }
    if(vmufs_mutex_unlock()!=0) return fail(s,"Cannot unlock VMU image reader");
    return ok;
}
/* Defined beside the importer's shared recovery machinery below. The menu
 * pins its listed snapshot; it does not restart a fresh wizard capture. */
static bool capture_save_image(struct session *s,const struct snapshot *snap,
    struct snapshot *check,uint8_t *data);
static bool capture_backup_save(struct session *s,const struct snapshot *snap,
    struct snapshot *check,const uint8_t *entry,uint8_t *data);
void kui_vmu_app_run(unsigned action,unsigned slot,unsigned page,unsigned selected,
    struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!out) return;
    if(!log) log=quiet_log;
    memset(out,0,sizeof(*out));out->slot=slot;
    struct session s={out,log,cancel,progress,NULL,slot/2,slot%2+1,false};
    struct snapshot *snap=NULL,*check=NULL;uint8_t *data=NULL;
    struct vmu_volume volume={0};bool ok=false;
    pending_preview=PREVIEW_NONE;
    if(slot>=8 || action>4) {fail(&s,"Invalid VMU slot or action");goto done;}
    if(!action) listed[slot].valid=false;
    if(cancelled(&s)) goto done;
    s.device=maple_enum_dev((int)s.port,(int)s.unit);
    if(!s.device || !s.device->valid || !(s.device->info.functions&MAPLE_FUNC_MEMCARD)) {
        listed[slot].valid=false;fail(&s,"No VMU in the selected slot");goto done;
    }
    out->present=true;status(&s,"Reading VMU %c%u...",'A'+s.port,s.unit);
    if(action && !listed[slot].valid) {
        fail(&s,"Refresh the selected VMU list before backing up");goto done;
    }
    snap=malloc(sizeof(*snap));
    if(!snap) {fail(&s,"Not enough RAM for VMU directory");goto done;}
    if(!locked_snapshot(&s,snap)) goto done;
    fill_view(&s,snap,page);
    if(!action) {
        physical_descriptions(&s,snap);
        listed[slot].device=s.device;listed[slot].fingerprint=snap->fingerprint;
        listed[slot].page=out->page;listed[slot].valid=true;
        status(&s,"VMU %c%u: %u saves, %u free blocks",'A'+s.port,s.unit,snap->count,snap->free_blocks);
        if(!snap->count) status(&s,"VMU %c%u is empty; %u free blocks",'A'+s.port,s.unit,snap->free_blocks);
        ok=true;goto done;
    }
    if(listed[slot].device!=s.device || listed[slot].fingerprint!=snap->fingerprint) {
        listed[slot].valid=false;fail(&s,"VMU changed since listing; refresh before backup");goto done;
    }
    if(!snap->count && action!=3) {fail(&s,"The selected VMU has no saves to back up");goto done;}
    if(action==1 && (page!=out->page || selected>=out->count)) {
        fail(&s,"Selected VMU save is no longer available");goto done;
    }
    if(action>=3) out->status.total=IMAGE_BYTES;
    unsigned first=action==1?page*KUI_VMU_ROWS+selected:0,end=action==1?first+1:snap->count;
    for(unsigned i=first;action<3 && i<end;i++) out->status.total+=(uint64_t)le16(snap->directory+snap->entries[i]*32+24)*BLOCK_BYTES;
    check=malloc(sizeof(*check));
    if(!check) {fail(&s,"Not enough RAM for VMU verification");goto done;}
    if(!vmu_volume_open(&s,&volume,true)) goto done;
    char folder[KUI_DEST_JOB_CAP];
    if(!new_folder(&s,folder)) goto done;
    if(action>=3) {
        bool saves_only=action==4;
        data=malloc(IMAGE_BYTES);
        if(!data) {fail(&s,"Not enough RAM for complete VMU image");goto done;}
        status(&s,saves_only?"Reading and checking all VMU saves...":"Reading all 256 VMU blocks...");
        if(saves_only) {
            if(!capture_save_image(&s,snap,check,data)) goto done;
        } else if(!capture_image(&s,data,false) || !capture_image(&s,data,true)) goto done;
        if(!check_snapshot(&s,snap,check)) goto done;
        const char *leaf=saves_only?"saves.vmd":"card.vmd";
        char path[KUI_DEST_PATH_CAP];snprintf(path,sizeof(path),"%s/%s",folder,leaf);
        status(&s,saves_only?"Saving and verifying VMU saves image...":"Saving and verifying complete VMU image...");
        uint8_t proof[32]={0};memcpy(proof,"KUIVMD1",7);
        put32(proof+8,IMAGE_BYTES);put32(proof+12,kui_crc32(0,data,IMAGE_BYTES));
        put32(proof+28,kui_crc32(0,proof,28));
        /* An interrupted internal image must not appear in the browser as
         * an external VMD with no proof. Publish the sidecar first. */
        char sidecar[KUI_DEST_PATH_CAP];snprintf(sidecar,sizeof(sidecar),"%s/%s.crc",folder,leaf);
        if(!save_file(&s,sidecar,proof,sizeof(proof)) || !save_file(&s,path,data,IMAGE_BYTES) ||
           !check_snapshot(&s,snap,check) || !verify_card_files(&s,path,sidecar,data,proof)) goto done;
        static const uint8_t note[]="K-UI complete 131072-byte raw VMU image, blocks 0..255.\n"
            "Source read only; two full captures agreed; SD reread and CRC verified.\n"
            "No whole-card image restore is implemented. Keep card.vmd.crc with card.vmd.\n";
        static const uint8_t saves_note[]="K-UI all-saves backup: a rebuilt 131072-byte, 200-block VMU image.\n"
            "Contains every checked save, original filenames, timestamps and file metadata;\n"
            "allocation pointers are relocated. Unused flash and physical system bytes\n"
            "are not copied. This is not an exact raw image of the physical VMU.\n"
            "Source read only. Payloads were independently reread; later differences\n"
            "require three fresh matching whole-save copies within six acquisitions.\n"
            "SD files were reread byte-for-byte and CRC verified. Keep saves.vmd.crc.\n"
            "Browse saves.vmd in K-UI to extract saves; whole-card restore is unavailable.\n";
        char marker[KUI_DEST_PATH_CAP];snprintf(marker,sizeof(marker),"%s/complete.txt",folder);
        if(!save_file(&s,marker,saves_only?saves_note:note,saves_only?sizeof(saves_note)-1:sizeof(note)-1) ||
           !verify_card_files(&s,path,sidecar,data,proof)) goto done;
        strcpy(out->backup_path,path);
        out->status.done=IMAGE_BYTES;status(&s,saves_only?"Verified saves VMD: %s":"Verified full-card VMD: %s",out->backup_path+2);ok=true;goto done;
    }
    uint32_t crc[FILES_MAX];
    if(log) log("VMU backup: %s (.vms raw payload; .dir original metadata; no VMU writes)",folder+2);
    for(unsigned i=first;i<end;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        size_t bytes=(size_t)le16(entry+24)*BLOCK_BYTES;
        char name[16];display_name(name,entry);
        status(&s,"Reading %s (%u/%u)...",name,i-first+1,end-first);
        data=malloc(bytes);
        if(!data) {fail(&s,"Not enough RAM for VMU save payload");goto done;}
        if(!capture_backup_save(&s,snap,check,entry,data)) goto done;
        status(&s,"Saving and rereading %s...",name);
        crc[i]=kui_crc32(0,data,bytes);
        if(!publish_save(&s,folder,entry,data,i)) goto done;
        out->backup_path[0]=0; /* The archive result describes the whole folder. */
        free(data);data=NULL;out->status.done+=bytes;
        status(&s,"Verified %s (%u/%u)",name,i-first+1,end-first);
    }
    if(!check_snapshot(&s,snap,check) || !verify_exports(&s,folder,snap,first,end,crc)) goto done;
    static const uint8_t note[]=
        "K-UI VMU backup completed. Each .vms is a raw, 512-byte-block-padded\n"
        "VMU file payload. Its .dir is the original 32-byte directory entry,\n"
        "not a VMI file. Preserve both files. This is not a whole-card image.\n"
        "All saved files were closed, reopened and compared byte-for-byte\n"
        "with the VMU bytes read, with CRC32 also checked. The .crc proof\n"
        "records protect the metadata and payload for restore. Preserve them.\n"
        "Source saves were independently reread, with bounded whole-save recovery\n"
        "on later differences. The VMU was read only during this backup.\n";
    char marker[KUI_DEST_PATH_CAP];snprintf(marker,sizeof(marker),"%s/complete.txt",folder);
    if(!save_file(&s,marker,note,sizeof(note)-1) || !verify_exports(&s,folder,snap,first,end,crc)) goto done;
    status(&s,"Verified %u saves: %s",end-first,folder+2);ok=true;
done:
    free(data);free(check);free(snap);
    if(!vmu_volume_close(&s,&volume)) ok=false;
    out->status.complete=ok;out->status.passed=ok;
    if(progress) progress(&out->status);
}

static bool extension_is(const char *extension,const char *expected) {
    if(extension[0]!='.') return false;
    for(unsigned i=0;i<3;i++) {
        unsigned char c=(unsigned char)extension[i+1];
        if(c>='A' && c<='Z') c=(unsigned char)(c-'A'+'a');
        if(c!=(unsigned char)expected[i]) return false;
    }
    return extension[4]==0;
}
static bool backup_path(const char *path,char peer[KUI_VMU_BACKUP_PATH_CAP],const char *source_ext,const char *ext) {
    static const char prefix[]="0:" BACKUP_ROOT "/";
    if(!path || strncmp(path,prefix,sizeof(prefix)-1)) return false;
    size_t length=strlen(path);
    if(length>=KUI_VMU_BACKUP_PATH_CAP || length<sizeof(prefix)+5 || !extension_is(path+length-4,source_ext)) return false;
    const char *folder=path+sizeof(prefix)-1,*slash=strchr(folder,'/');
    if(!slash || slash-folder!=7 || path+length-4==slash+1 || folder[2]!='-') return false;
    bool physical=folder[0]>='A' && folder[0]<='D' && folder[1]>='1' && folder[1]<='2';
    if(!physical && (strncmp(folder,"VS-",3) ||
       (strcmp(source_ext,"vms") && strcmp(slash+1,"card.vmd")))) return false;
    for(unsigned i=3;i<7;i++) if(folder[i]<'0' || folder[i]>'9') return false;
    for(const char *p=slash+1;p<path+length-4;p++)
        if(!((*p>='a'&&*p<='z') || (*p>='A'&&*p<='Z') || (*p>='0'&&*p<='9') || *p=='_' || *p=='-')) return false;
    memcpy(peer,path,length-3);memcpy(peer+length-3,ext,4);return true;
}
static bool source_path(const char *path,char peer[KUI_VMU_BACKUP_PATH_CAP],const char *ext) {
    return backup_path(path,peer,"vms",ext);
}
static bool collection_image_path(const char *path) {
    return kui_vmu_library_path(path);
}
static bool image_path(const char *path) {
    char peer[KUI_VMU_BACKUP_PATH_CAP];
    return collection_image_path(path) || backup_path(path,peer,"vmd","vmd");
}
static bool load_exact(struct session *s,const char *path,void *data,size_t size) {
    FIL file;FRESULT r=f_open(&file,path,FA_READ);
    if(r!=FR_OK) return fail(s,"Backup is incomplete: .vms, .dir and .crc are required");
    bool ok=f_size(&file)==size;
    if(!ok) fail(s,"Backup file length differs from its recorded size");
    size_t at=0;
    while(ok && at<size) {
        if(cancelled(s)) {ok=false;break;}
        UINT amount=(UINT)(size-at>4096?4096:size-at),got=0;
        r=f_read(&file,(uint8_t *)data+at,amount,&got);
        if(r!=FR_OK || got!=amount) {ok=fail(s,"Cannot read complete SD backup");break;}
        at+=got;
    }
    if(f_close(&file)!=FR_OK) ok=fail(s,"Cannot close SD backup");
    return ok;
}
static bool read_backup_metadata(struct session *s,const char *path,uint8_t entry[32],uint8_t proof[32]) {
    char peer[KUI_VMU_BACKUP_PATH_CAP];
    if(!source_path(path,peer,"crc")) return fail(s,"Select a K-UI backup from the backup browser");
    if(!load_exact(s,peer,proof,32)) return false;
    if(memcmp(proof,"KUIVMU1\0",8) || le32(proof+28)!=kui_crc32(0,proof,28) ||
       le32(proof+20) || le32(proof+24)) return fail(s,"Backup CRC record is damaged or unsupported");
    source_path(path,peer,"dir");
    if(!load_exact(s,peer,entry,32)) return false;
    unsigned blocks=le16(entry+24),header=le16(entry+26);
    if(kui_crc32(0,entry,32)!=le32(proof+12) || (entry[0]!=0x33 && entry[0]!=0xcc) ||
       !blocks || blocks>255 || header>=blocks || le32(proof+8)!=blocks*BLOCK_BYTES)
        return fail(s,"Backup metadata or its CRC is invalid");
    if(!entry[4]) return fail(s,"Backup has no VMU filename");
    return true;
}
/* An archival copy may preserve nonstandard flags. Its original name
 * can still be shown if the metadata and sizes check out. Every restore
 * and publication must continue to pass the stricter flag checks. */
static bool restore_flags_supported(const uint8_t entry[32]) {
    return (entry[1]==0 || entry[1]==0xff) && !entry[28];
}
static bool load_metadata(struct session *s,const char *path,uint8_t entry[32],uint8_t proof[32]) {
    if(!read_backup_metadata(s,path,entry,proof)) return false;
    if(!restore_flags_supported(entry)) return fail(s,"Archive only. Unsupported VMU save flags.");
    return true;
}
/* The staging readback alone cannot protect against a missing or damaged
 * final path after subsequent SD writes. Use the real restore parser and
 * compare the complete published payload before permitting a VMU change. */
static bool verify_bundle(struct session *s,const char *path,const uint8_t entry[32],
                          const uint8_t *data,uint32_t pinned_crc) {
    uint8_t stored[32],proof[32];
    size_t size=(size_t)le16(entry+24)*BLOCK_BYTES;
    if(load_metadata(s,path,stored,proof) && !memcmp(stored,entry,32) &&
       le32(proof+16)==pinned_crc && verify_file(s,path,data,size,pinned_crc)) return true;
    s->out->backup_path[0]=0;
    if(!s->out->status.stopped && !s->out->status.errors)
        fail(s,"Final SD backup check failed. Keep the source save.");
    return false;
}
/* VMU directory times describe the game's save, not when it was backed
 * up. Individual bundles publish the proof last. VMDs use the image's own
 * SD modification time. Both are local FAT time, including on exFAT. */
static uint32_t backup_stamp(const FILINFO *info) {
    struct kui_datetime t={1980u+(info->fdate>>9),(info->fdate>>5)&15u,info->fdate&31u,
        info->ftime>>11,(info->ftime>>5)&63u,(info->ftime&31u)*2u};
    /* Drop the current no-RTC date and the old fixed diagnostic stamp. */
    if(!kui_datetime_valid(&t) || (t.year==1980 && t.month==1 && t.day==1) ||
       (t.year==2026 && t.month==9 && t.day==16 && !info->ftime)) return 0;
    return ((uint32_t)info->fdate<<16)|info->ftime;
}
static void format_backup_stamp(char *text,size_t cap,uint32_t stamp) {
    if(!stamp) {snprintf(text,cap,"Time unknown");return;}
    snprintf(text,cap,"%04u-%02u-%02u %02u:%02u:%02u",1980u+(unsigned)(stamp>>25),
        (unsigned)(stamp>>21)&15u,(unsigned)(stamp>>16)&31u,(unsigned)(stamp>>11)&31u,
        (unsigned)(stamp>>5)&63u,(unsigned)(stamp&31u)*2u);
}
static void backup_title(char *title,size_t cap,const uint8_t entry[32],
                         const uint8_t *header,size_t remaining) {
    struct kui_vmu_import_entry hint={0};
    memcpy(hint.name,entry+4,12u);
    struct kui_vmu_description parsed;
    if(header && kui_vmu_description_parse(header,128u,remaining,&parsed)) {
        memcpy(hint.short_description,header,16u);
        memcpy(hint.long_description,header+16u,32u);
        memcpy(hint.application,header+48u,16u);
    }
    const char *label=kui_vmu_import_save_label(&hint);
    if(label) kui_sjis_to_utf8(title,cap,(const uint8_t *)label,strlen(label));
}
/* GUI-only, transient index. No file handles, save bytes or permission to
 * restore survive enumeration. A page turn copies just its eight rows. */
enum backup_type { BACKUP_SAVE, BACKUP_ARCHIVE, BACKUP_UNCHECKED, BACKUP_IMAGE };
struct kui_vmu_backup_item {
    enum backup_type type;
    uint32_t bytes,stamp;
    char title[97]; /* 32 Shift-JIS bytes, at most 3 UTF-8 bytes each */
    char path[];
};
static const char *backup_folder(const char *path) {
    return path+sizeof("0:" BACKUP_ROOT "/")-1u;
}
static int title_order(const char *a,const char *b) {
    for(;;) {
        unsigned x=(unsigned char)*a++,y=(unsigned char)*b++;
        if(x>='a' && x<='z') x-='a'-'A';
        if(y>='a' && y<='z') y-='a'-'A';
        if(x!=y || !x) return (int)x-(int)y;
    }
}
static int backup_title_order(const struct kui_vmu_backup_item *a,const struct kui_vmu_backup_item *b) {
    /* A card is a container and can cover many games. List cards last. */
    int group=(a->type==BACKUP_IMAGE)-(b->type==BACKUP_IMAGE);
    return group?group:title_order(a->title,b->title);
}
static int backup_order(const void *left,const void *right) {
    const struct kui_vmu_backup_item *a=*(struct kui_vmu_backup_item *const *)left;
    const struct kui_vmu_backup_item *b=*(struct kui_vmu_backup_item *const *)right;
    int title=backup_title_order(a,b);
    if(title) return title;
    if(a->stamp!=b->stamp) return a->stamp>b->stamp?-1:1;
    /* Two copies can have the same FAT timestamp, or no known time. */
    return strcmp(b->path,a->path);
}
static void backup_filename_title(struct kui_vmu_backup_item *row,const char *leaf) {
    size_t n=strlen(leaf)-4u;
    if(n>4u && leaf[3]=='_' && strspn(leaf,"0123456789")==3u) {leaf+=4;n-=4;}
    /* The SD name has a sequence number and replaces punctuation with
     * underscores. Never feed this display hint into restore or the wizard. */
    if(n<=12u) {
        struct kui_vmu_import_entry hint={0};
        memcpy(hint.name,leaf,n);
        const char *label=kui_vmu_import_save_label(&hint);
        if(label && kui_sjis_to_utf8(row->title,sizeof(row->title),(const uint8_t *)label,strlen(label))) return;
    }
    snprintf(row->title,sizeof(row->title),"%.*s",(int)n,leaf);
}
static void backup_row_title(struct kui_vmu_backup_item *row) {
    /* backup_path() admitted exactly seven folder characters and a slash. */
    const char *folder=backup_folder(row->path),*leaf=folder+8;
    if(row->type==BACKUP_IMAGE) {
        if(!strncmp(folder,"VS-",3)) strcpy(row->title,"Virtual VMU recovery");
        else if(!title_order(leaf,"saves.vmd")) strcpy(row->title,"VMU save collection");
        else if(!title_order(leaf,"card.vmd")) strcpy(row->title,"Full VMU image");
        else snprintf(row->title,sizeof(row->title),"%.96s",leaf);
        return;
    }
    struct kui_vmu_view scratch={0};
    struct session optional={&scratch,quiet_log,NULL,NULL,NULL,0,0,true};
    uint8_t entry[32],proof[32],header[128];FIL file;UINT got=0;
    if(!read_backup_metadata(&optional,row->path,entry,proof) || le32(proof+8)!=row->bytes) {
        row->type=BACKUP_UNCHECKED;
        backup_filename_title(row,leaf);return;
    }
    size_t offset=(size_t)le16(entry+26)*BLOCK_BYTES;
    bool read=false;
    if(f_open(&file,row->path,FA_READ)==FR_OK) {
        read=f_size(&file)==row->bytes && f_lseek(&file,offset)==FR_OK &&
            f_read(&file,header,sizeof(header),&got)==FR_OK && got==sizeof(header);
        if(f_close(&file)!=FR_OK) read=false;
    }
    if(!restore_flags_supported(entry)) row->type=BACKUP_ARCHIVE;
    else if(!read) row->type=BACKUP_UNCHECKED;
    backup_title(row->title,sizeof(row->title),entry,read?header:NULL,row->bytes-offset);
    if(!row->title[0]) backup_filename_title(row,leaf);
}
void kui_vmu_backup_index_clear(struct kui_vmu_backup_index *index) {
    for(unsigned i=0;i<index->count;i++) free(index->rows[i]);
    free(index->rows);memset(index,0,sizeof(*index));
}
static bool append_backup(struct kui_vmu_backup_index *index,const char *path,uint32_t bytes,
                          bool image,const FILINFO *info) {
    if(index->count==index->capacity) {
        if(index->capacity>UINT32_MAX/2u/sizeof(*index->rows)) return false;
        unsigned n=index->capacity?index->capacity*2u:32u;
        void *grown=realloc(index->rows,n*sizeof(*index->rows));
        if(!grown) return false;
        index->rows=grown;index->capacity=n;
    }
    struct kui_vmu_backup_item *row=calloc(1,sizeof(*row)+strlen(path)+1u);
    if(!row) return false;
    strcpy(row->path,path);row->bytes=bytes;row->type=image?BACKUP_IMAGE:BACKUP_SAVE;
    row->stamp=backup_stamp(info);
    backup_row_title(row);
    index->rows[index->count++]=row;return true;
}
/* Find the matching title's [first, end) in the sorted metadata. A title can
 * span many pages. No directory visits or per-save storage are needed. */
static unsigned backup_title_bound(const struct kui_vmu_backup_index *index,unsigned at,bool end) {
    unsigned lo=end?at+1u:0,hi=end?index->count:at;
    while(lo<hi) {
        unsigned mid=lo+(hi-lo)/2u;
        int order=backup_title_order(index->rows[mid],index->rows[at]);
        if(order<0 || (end && !order)) lo=mid+1u;
        else hi=mid;
    }
    return lo;
}
static bool backup_page(struct kui_vmu_backup_index *index,struct session *s,const char *focus,
                        struct kui_vmu_backup_view *out) {
    if(focus && *focus) {
        unsigned i=0;
        while(i<index->count && strcmp(index->rows[i]->path,focus)) ++i;
        if(i==index->count) return fail(s,"Saved backup missing. Check SD and refresh.");
        out->page=i/KUI_VMU_ROWS;
    }
    out->total=index->count;
    unsigned first=0,end=0;
    for(unsigned i=out->page*KUI_VMU_ROWS;i<index->count && out->count<KUI_VMU_ROWS;i++) {
        const struct kui_vmu_backup_item *item=index->rows[i];
        struct kui_vmu_backup_entry *row=&out->entries[out->count++];
        const char *folder=backup_folder(item->path);
        snprintf(row->name,sizeof(row->name),"%.15s",folder+8);
        snprintf(row->folder,sizeof(row->folder),"%.7s",folder);
        strcpy(row->path,item->path);strcpy(row->titles,item->title);row->bytes=item->bytes;
        format_backup_stamp(row->label,sizeof(row->label),item->stamp);
        if(item->type!=BACKUP_IMAGE && item->title[0]) {
            if(i>=end) {
                first=backup_title_bound(index,i,false);
                end=backup_title_bound(index,i,true);
            }
            /* SD rows use the game summary for the selected title's
             * position. Image, warning and restore metadata stay separate. */
            if(end-first>1)
                snprintf(row->games,sizeof(row->games),"Same title %u of %u",i-first+1u,end-first);
        }
        if(item->type==BACKUP_ARCHIVE) strcpy(row->contents,"Archive only. Unsupported VMU save flags.");
        if(item->type==BACKUP_UNCHECKED) strcpy(row->contents,"Unverified details. Press A to check this backup.");
    }
    status(s,out->total?"%u backups. Choose a save or browse a VMU image.":"No backups; back up a save or a full VMU image",out->total);
    return true;
}
void kui_vmu_backups_run(unsigned page,struct kui_vmu_backup_view *out,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    kui_vmu_backups_focus(page,NULL,out,log,cancel,progress);
}
void kui_vmu_backups_focus(unsigned page,const char *focus,struct kui_vmu_backup_view *out,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    struct kui_vmu_backup_index index={0};
    kui_vmu_backups_browse(&index,false,page,focus,out,log,cancel,progress);
    kui_vmu_backup_index_clear(&index);
}
void kui_vmu_backups_browse(struct kui_vmu_backup_index *index,bool paging,unsigned page,const char *focus,
    struct kui_vmu_backup_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!index || !out) return;
    pending_preview=PREVIEW_NONE;
    memset(out,0,sizeof(*out));out->page=page;
    struct kui_vmu_view scratch={0};struct session s={&scratch,log?log:quiet_log,cancel,progress,NULL,0,0,false};
    struct vmu_volume volume={0};bool ok=false,root_open=false,sub_open=false;
    void *metadata=NULL;bool cached=false;
    DIR root,sub;FILINFO folder,file;
    if(page>UINT32_MAX/KUI_VMU_ROWS) {fail(&s,"Invalid backup page");goto done;}
    if(cancelled(&s)) goto done;
    if(paging && index->count && (!focus || !*focus)) {
        ok=backup_page(index,&s,NULL,out);goto done;
    }
    kui_vmu_backup_index_clear(index);
    if(!vmu_volume_open(&s,&volume,false)) goto done;
    FRESULT r=f_opendir(&root,"0:" BACKUP_ROOT);
    if(r==FR_NO_PATH || r==FR_NO_FILE) {ok=backup_page(index,&s,focus,out);goto done;}
    if(r!=FR_OK) {fail(&s,"Cannot open VMU backup folder");goto done;}
    /* Looking up each save's CRC, directory entry and title revisits the
     * same folders. Memoize only this listing, never a preview or restore.
     * A missing scratch buffer simply uses ordinary reads. */
    const size_t bytes=32u*(512u+sizeof(uint32_t));
    metadata=malloc(bytes);
    cached=metadata && kui_media_read_cache_begin(metadata,bytes);
    root_open=true;status(&s,"Reading VMU backup titles...");
    while(true) {
        if(cancelled(&s)) goto done;
        r=f_readdir(&root,&folder);
        if(r!=FR_OK) {fail(&s,"Cannot read VMU backup folders");goto done;}
        if(!folder.fname[0]) break;
        if(!(folder.fattrib&AM_DIR) || strlen(folder.fname)!=7) continue;
        char directory[KUI_VMU_BACKUP_PATH_CAP];
        int n=snprintf(directory,sizeof(directory),"0:" BACKUP_ROOT "/%s",folder.fname);
        if(n<0 || n>=(int)sizeof(directory)) continue;
        if(f_opendir(&sub,directory)!=FR_OK) {fail(&s,"Cannot open saved VMU backup");goto done;}
        sub_open=true;
        while(true) {
            if(cancelled(&s)) goto done;
            r=f_readdir(&sub,&file);
            if(r!=FR_OK) {fail(&s,"Cannot read VMU backup files");goto done;}
            if(!file.fname[0]) break;
            size_t length=strlen(file.fname);
            if((file.fattrib&AM_DIR) || length<5) continue;
            bool is_image=extension_is(file.fname+length-4,"vmd");
            if(!is_image && !extension_is(file.fname+length-4,"vms")) continue;
            char path[KUI_VMU_BACKUP_PATH_CAP],peer[KUI_VMU_BACKUP_PATH_CAP];
            n=snprintf(path,sizeof(path),"%s/%s",directory,file.fname);
            if(n<0 || n>=(int)sizeof(path)) continue;
            if(is_image) {if(!image_path(path)) continue;}
            else if(!source_path(path,peer,"crc")) continue;
            FILINFO proof_info;FRESULT proof_result=is_image?FR_OK:f_stat(peer,&proof_info);
            if(proof_result==FR_NO_FILE || proof_result==FR_NO_PATH) continue; /* Legacy backup: no restore proof. */
            if(proof_result!=FR_OK) {fail(&s,"Cannot inspect backup CRC record");goto done;}
            if(!append_backup(index,path,(uint32_t)file.fsize,is_image,is_image?&file:&proof_info)) {
                fail(&s,"Not enough memory to sort all backups. Refresh to retry.");goto done;
            }
            if(!(index->count%KUI_VMU_ROWS)) status(&s,"Reading VMU backup titles... %u",index->count);
        }
        if(f_closedir(&sub)!=FR_OK) {sub_open=false;fail(&s,"Cannot close backup directory");goto done;}
        sub_open=false;
    }
    if(cancelled(&s)) goto done;
    if(index->count>1u) qsort(index->rows,index->count,sizeof(*index->rows),backup_order);
    ok=backup_page(index,&s,focus,out);
done:
    if(sub_open && f_closedir(&sub)!=FR_OK) {fail(&s,"Cannot close backup directory");ok=false;}
    if(root_open && f_closedir(&root)!=FR_OK) {fail(&s,"Cannot close backup directory");ok=false;}
    if(cached) kui_media_read_cache_end();
    free(metadata);
    if(!vmu_volume_close(&s,&volume)) ok=false;
    if(!ok) {kui_vmu_backup_index_clear(index);memset(out,0,sizeof(*out));out->page=page;}
    scratch.status.complete=ok;scratch.status.passed=ok;out->status=scratch.status;
    if(progress) progress(&out->status);
}
static bool fits_destination(struct session *s,const struct snapshot *snap,const uint8_t entry[32]) {
    if(le16(entry+24)>snap->free_blocks) return fail(s,"Not enough free blocks; existing saves will not be removed");
    if(snap->count>=snap->directory_blocks*16) return fail(s,"VMU directory is full");
    unsigned owned=0,allocated=0;
    for(unsigned i=0;i<snap->user_blocks;i++) if(le16(snap->fat+i*2)!=0xfffc) ++allocated;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *old=snap->directory+snap->entries[i]*32;
        owned+=le16(old+24);
        if(entry[0]==0xcc && old[0]==0xcc)
            return fail(s,"Destination already has a VMU mini-game; no overwrite is allowed");
        if(!strncmp((const char *)old+4,(const char *)entry+4,12))
            return fail(s,"That save already exists; choose another VMU (no overwrite)");
        for(unsigned j=0;j<i;j++)
            if(!strncmp((const char *)old+4,(const char *)snap->directory+snap->entries[j]*32+4,12))
                return fail(s,"Destination has duplicate VMU names; restore refused");
    }
    if(owned!=allocated) return fail(s,"Destination has unowned allocated blocks; restore refused");
    if(entry[0]==0xcc)
        for(unsigned block=0;block<le16(entry+24);block++)
            if(le16(snap->fat+block*2)!=0xfffc)
                return fail(s,"VMU mini-game needs contiguous free blocks starting at block 0");
    return true;
}
/* Both operations publish two pieces of metadata in opposite order. The
 * unchanged half must still match before we replace it, even when Maple
 * reports the same device. Never try to undo a partially committed change. */
static bool metadata_matches(struct session *s,struct snapshot *check,const struct snapshot *original,
                             const void *fat,const void *directory) {
    return read_snapshot(s,check) && !memcmp(check->root,original->root,BLOCK_BYTES) &&
           !memcmp(check->fat,fat,BLOCK_BYTES) &&
           !memcmp(check->directory,directory,original->directory_blocks*BLOCK_BYTES);
}
/* Uses upstream metadata commit primitives and data-down/game-up free-block
 * selection. Each payload write checks device identity; the upstream whole-file
 * writer lacks that boundary. Preserves metadata and verifies free-block data
 * before publishing FAT/directory. No rollback is attempted after metadata
 * failure: a torn flash write cannot safely be undone by assuming its result. */
static bool restore_write(struct session *s,const struct snapshot *original,struct snapshot *check,
                          const uint8_t entry[32],uint8_t *data,bool *unverified) {
    if(unverified) *unverified=false;
    vmu_root_t root;vmu_dir_t added;uint16_t fat[256];
    vmu_dir_t *dir=malloc(original->directory_blocks*BLOCK_BYTES);
    if(!dir) return fail(s,"Not enough RAM for VMU restore directory");
    _Static_assert(sizeof(root)==BLOCK_BYTES,"VMU root layout");
    _Static_assert(sizeof(added)==32,"VMU directory layout");
    memcpy(&root,original->root,sizeof(root));memcpy(&added,entry,sizeof(added));
    memcpy(fat,original->fat,sizeof(fat));memcpy(dir,original->directory,original->directory_blocks*BLOCK_BYTES);
    bool ok=false,locked=false,metadata_started=false;
    if(vmufs_mutex_lock()!=0) {fail(s,"Cannot lock VMU restore");goto done;}
    locked=true;
    status(s,"Writing new save to free VMU blocks...");
    if(!read_snapshot(s,check) || !snapshots_equal(check,original)) {
        if(!s->out->status.errors && !s->out->status.stopped) fail(s,"VMU changed before restore; preview again");
        goto done;
    }
    if(!fits_destination(s,check,entry)) goto done;
    if(cancelled(s) || !same_device(s)) goto done;
    unsigned free_entry=0;
    while(free_entry<root.dir_size*16u && dir[free_entry].filetype) ++free_entry;
    if(free_entry>=root.dir_size*16u) {fail(s,"VMU directory became full");goto done;}
    uint16_t selected[256];unsigned found=0;
    for(unsigned i=0;i<root.blk_cnt && found<added.filesize;i++) {
        unsigned block=added.filetype==0xcc?i:root.blk_cnt-1-i;
        /* A mini-game executes directly from the prefix starting at block 0.
         * The destination checks above require every prefix block to be free. */
        if(added.filetype==0xcc && fat[block]!=0xfffc) break;
        if(fat[block]==0xfffc) selected[found++]=(uint16_t)block;
    }
    if(!found || found!=added.filesize) {fail(s,"VMU free-block count changed");goto done;}
    added.firstblk=selected[0];uint8_t bytes[BLOCK_BYTES];
    for(unsigned i=0;i<found;i++) {
        /* The first block was checked by read_snapshot above. A card can
         * change during a long transfer, so recheck allocation between writes. */
        if(i) {
            if(!read_block(s,root.fat_loc,bytes)) goto done;
            if(memcmp(bytes,original->fat,BLOCK_BYTES)) {
                fail(s,"VMU allocation changed during transfer; no save was published");goto done;
            }
        }
        if(cancelled(s) || !same_device(s)) goto done;
        if(vmu_block_write(s->device,selected[i],data+i*BLOCK_BYTES)!=0) {
            fail(s,"VMU data write failed; no new FAT or directory was published");goto done;
        }
        if(cancelled(s) || !same_device(s)) goto done;
        fat[selected[i]]=i+1<found?selected[i+1]:0xfffa;
    }
    dir[free_entry]=added;dir[free_entry].dirty=1;
    /* Progress notification may yield to the UI. Read back both the payload
     * and metadata after it, before publishing either FAT or directory. */
    status(s,"Committing VMU save; keep the VMU connected...");
    unsigned at=added.firstblk;
    for(unsigned i=0;i<added.filesize;i++) {
        if(!read_block(s,at,bytes)) goto done;
        if(memcmp(bytes,data+i*BLOCK_BYTES,BLOCK_BYTES)) {fail(s,"VMU data readback mismatch; save was not published");goto done;}
        at=fat[at];
    }
    if(cancelled(s) || !same_device(s)) goto done;
    if(!read_snapshot(s,check)) goto done;
    if(!snapshots_equal(original,check)) {
        fail(s,"VMU changed during transfer; no save was published");goto done;
    }
    if(cancelled(s) || !same_device(s)) goto done;
    /* The final commit and check must finish even if Stop is pressed. */
    kui_cancel_fn previous_cancel=s->cancel;s->cancel=NULL;metadata_started=true;
    if(vmufs_fat_write(s->device,&root,fat)!=0 || !same_device(s)) {
        fail(s,"VMU FAT commit failed; card is unverified, retain the SD backup");goto committed_done;
    }
    if(!metadata_matches(s,check,original,fat,original->directory)) {
        fail(s,"VMU changed at FAT commit; card is unverified, retain the SD backup");goto committed_done;
    }
    if(vmufs_dir_write(s->device,&root,dir)!=0 || !same_device(s)) {
        fail(s,"VMU directory commit failed; card is unverified, retain the SD backup");goto committed_done;
    }
    if(!metadata_matches(s,check,original,fat,dir)) {
        fail(s,"VMU metadata readback differs; restore is not verified");goto committed_done;
    }
    at=added.firstblk;
    for(unsigned i=0;i<added.filesize;i++) {
        if(!read_block(s,at,bytes) || memcmp(bytes,data+i*BLOCK_BYTES,BLOCK_BYTES)) {
            fail(s,"Final VMU payload readback failed; restore is not verified");goto committed_done;
        }
        at=fat[at];s->out->status.done+=(uint64_t)BLOCK_BYTES;
    }
    ok=true;
committed_done:
    s->cancel=previous_cancel;
done:
    if(locked && vmufs_mutex_unlock()!=0) {fail(s,"Cannot unlock VMU restore");ok=false;}
    if(metadata_started && !ok && s->log) s->log("VMU RESTORE UNVERIFIED: metadata commit began; inspect the card, do not automatically retry");
    if(unverified) *unverified=metadata_started && !ok;
    free(dir);return ok;
}
void kui_vmu_restore_run(const char *path,unsigned slot,bool commit,
    struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!out) return;
    memset(out,0,sizeof(*out));out->slot=slot;
    struct session s={out,log?log:quiet_log,cancel,progress,NULL,slot/2,slot%2+1,false};
    struct snapshot *snap=NULL,*check=NULL;uint8_t *data=NULL,entry[32],proof[32];
    struct vmu_volume volume={0};bool ok=false;
    bool previewed=consume_preview(PREVIEW_RESTORE);
    if(slot>=8 || !path || strlen(path)>=KUI_VMU_BACKUP_PATH_CAP) {fail(&s,"Invalid restore destination or backup path");goto done;}
    if(commit && (!previewed || restore_preview.slot!=slot || strcmp(path,restore_preview.path))) {
        fail(&s,"Preview this backup and destination before confirming restore");goto done;
    }
    if(cancelled(&s)) goto done;
    s.device=maple_enum_dev((int)s.port,(int)s.unit);
    if(!s.device || !s.device->valid || !(s.device->info.functions&MAPLE_FUNC_MEMCARD)) {fail(&s,"No VMU in the selected destination slot");goto done;}
    out->present=true;
    if(!vmu_volume_open(&s,&volume,commit)) goto done;
    if(!vmu_sd_check(&restore_preview.sd,&volume.storage,!commit)) {
        fail(&s,"Backup card changed or unreadable. Preview the restore again.");goto done;
    }
    if(!load_metadata(&s,path,entry,proof)) goto done;
    size_t length=le32(proof+8);data=malloc(length);snap=malloc(sizeof(*snap));check=malloc(sizeof(*check));
    if(!data || !snap || !check) {fail(&s,"Not enough RAM for VMU restore verification");goto done;}
    status(&s,"Verifying complete SD backup...");
    if(!load_exact(&s,path,data,length)) goto done;
    if(kui_crc32(0,data,length)!=le32(proof+16)) {fail(&s,"Backup payload CRC32 mismatch; no VMU writes");goto done;}
    if(!locked_snapshot(&s,snap) || !fits_destination(&s,snap,entry)) goto done;
    out->free_blocks=snap->free_blocks;out->status.total=length;
    display_name(out->entries[0].name,entry);out->entries[0].bytes=(uint32_t)length;out->count=1;
    if(!commit) {
        /* The confirmation describes the bytes just verified, independently
         * of any cached listing, including after a same-path replacement. */
        size_t offset=(size_t)le16(entry+26)*BLOCK_BYTES;
        backup_title(out->status.lines[0],KUI_APP_LINE_CAP,entry,data+offset,length-offset);
        char peer[KUI_VMU_BACKUP_PATH_CAP],stamp[32]="Time unknown";FILINFO info;
        if(source_path(path,peer,"crc") && f_stat(peer,&info)==FR_OK)
            format_backup_stamp(stamp,sizeof(stamp),backup_stamp(&info));
        snprintf(out->status.lines[1],KUI_APP_LINE_CAP,"SD backup %.7s   %s",
            path+sizeof("0:" BACKUP_ROOT "/")-1u,stamp);
        out->status.line_count=2;
        memcpy(restore_preview.path,path,strlen(path)+1);restore_preview.device=s.device;
        restore_preview.fingerprint=snap->fingerprint;restore_preview.proof_crc=le32(proof+28);
        restore_preview.slot=slot;out->restore_ready=true;
        status(&s,"Restore %s: %u blocks to %c%u? Existing saves stay.",out->entries[0].name,(unsigned)(length/BLOCK_BYTES),'A'+s.port,s.unit);
        ok=true;goto done;
    }
    bool matches=restore_preview.device==s.device && restore_preview.fingerprint==snap->fingerprint &&
        restore_preview.proof_crc==le32(proof+28);
    if(!matches) {fail(&s,"Backup or VMU changed since preview; preview again");goto done;}
    /* Save exact destination metadata before touching free blocks. This does
     * not claim power-fail atomicity, and is never replayed automatically. */
    char folder[KUI_DEST_JOB_CAP],metadata[KUI_DEST_PATH_CAP];
    if(!new_folder(&s,folder)) goto done;
    snprintf(metadata,sizeof(metadata),"%s/before-restore.bin",folder);
    if(!save_file(&s,metadata,(const uint8_t *)snap,2*BLOCK_BYTES+snap->directory_blocks*BLOCK_BYTES)) goto done;
    s.log("VMU restore source=%s destination=%c%u metadata backup=%s",path+2,'A'+s.port,s.unit,metadata+2);
    /* Finish SD sync, release and card identity verification before the
     * first Maple write. An uncertain handback invalidates confirmation. */
    if(!verify_bundle(&s,path,entry,data,le32(proof+16)) || !vmu_volume_close(&s,&volume)) goto done;
    listed[slot].valid=false;
    if(!restore_write(&s,snap,check,entry,data,NULL)) goto done;
    out->free_blocks=check->free_blocks;
    status(&s,"Restored %s to %c%u; every byte verified",out->entries[0].name,'A'+s.port,s.unit);
    s.log("VMU restore verified name=%s bytes=%u CRC32=%08" PRIx32,out->entries[0].name,(unsigned)length,le32(proof+16));ok=true;
done:
    free(data);free(snap);free(check);
    if(!vmu_volume_close(&s,&volume)) {ok=false;out->restore_ready=false;}
    out->status.complete=ok;out->status.passed=ok;
    if(ok && !commit) pending_preview=PREVIEW_RESTORE;
    if(progress) progress(&out->status);
}

/* A managed deletion/copy must not make damaged metadata harder to diagnose.
 * read_snapshot has already checked chain ranges, lengths and shared blocks. */
static bool healthy_metadata(struct session *s,const struct snapshot *snap) {
    unsigned owned=0,allocated=0;
    for(unsigned i=0;i<snap->user_blocks;i++) if(le16(snap->fat+i*2)!=0xfffc) ++allocated;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        owned+=le16(entry+24);
        for(unsigned j=0;j<i;j++)
            if(!strncmp((const char *)entry+4,(const char *)snap->directory+snap->entries[j]*32+4,12))
                return fail(s,"VMU has duplicate save names; no managed write is allowed");
    }
    return owned==allocated || fail(s,"VMU has unowned allocated blocks; no managed write is allowed");
}
bool kui_vmu_import_publish_record(const uint8_t entry[32],const uint8_t *data,size_t length,
    const char *record,struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!out) return false;
    memset(out,0,sizeof(*out));
    struct session s={out,log?log:quiet_log,cancel,progress,NULL,0,1,true};
    bool ok=false;
    /* Imported first-block values are historical locations, not addresses to
     * dereference. Preserve them in .dir; restore allocates a new chain. */
    if(!entry || !data || !length || length>255u*BLOCK_BYTES || length%BLOCK_BYTES ||
       (entry[0]!=0x33 && entry[0]!=0xcc) || (entry[1]!=0 && entry[1]!=0xff) ||
       !entry[4] || le16(entry+24)!=length/BLOCK_BYTES ||
       le16(entry+26)>=length/BLOCK_BYTES || entry[28] || entry[29] || entry[30] || entry[31]) {
        fail(&s,"Invalid imported VMU save metadata or payload length");goto done;
    }
    out->status.total=length;out->count=out->total=1;
    display_name(out->entries[0].name,entry);out->entries[0].bytes=(uint32_t)length;
    if(cancelled(&s)) goto done;
    char folder[KUI_DEST_JOB_CAP],sidecar[KUI_DEST_PATH_CAP];
    uint32_t payload_crc=kui_crc32(0,data,length),record_crc=0;
    size_t record_length=record?strlen(record):0;
    if(!new_folder(&s,folder) || !publish_save(&s,folder,entry,data,0)) goto done;
    if(record) {
        record_crc=kui_crc32(0,record,record_length);
        snprintf(sidecar,sizeof(sidecar),"%s/import.txt",folder);
        if(!save_file(&s,sidecar,(const uint8_t *)record,record_length)) goto done;
    }
    if(!verify_bundle(&s,out->backup_path,entry,data,payload_crc)) goto done;
    static const uint8_t note[]="K-UI imported VMU save staged as verified .vms + .dir + .crc.\n"
        "No physical VMU was read or written. Restore is a separate preview/confirmation.\n";
    char marker[KUI_DEST_PATH_CAP];snprintf(marker,sizeof(marker),"%s/complete.txt",folder);
    if(!save_file(&s,marker,note,sizeof(note)-1)) goto done;
    /* The last two directory updates can affect earlier final names. Check
     * the entire published set after every write, including the marker. */
    if(record && !verify_file(&s,sidecar,(const uint8_t *)record,record_length,record_crc)) goto done;
    if(!verify_bundle(&s,out->backup_path,entry,data,payload_crc)) goto done;
    out->status.done=length;status(&s,"Imported save verified on SD; restore separately");ok=true;
done:
    if(!ok) out->backup_path[0]=0;
    out->status.complete=out->status.passed=ok;
    if(progress) progress(&out->status);
    return ok;
}

bool kui_vmu_import_publish(const uint8_t entry[32],const uint8_t *data,size_t length,
    struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    return kui_vmu_import_publish_record(entry,data,length,NULL,out,log,cancel,progress);
}

/* Remove the directory entry before freeing the chain. A failed/torn FAT write
 * then cannot cause a live entry to point at blocks marked free. A failed
 * directory write may affect neighboring entries: never retry it or report
 * success. Both exact metadata and restorable payload are already saved on SD. */

/* Raw VMD tools operate on our own documented byte layout, never on a VMU.
 * A full-image CRC pins the viewed file until the user explicitly refreshes. */
static struct {
    char path[KUI_VMU_BACKUP_PATH_CAP];
    struct vmu_sd_pin sd;
    uint32_t crc;
    bool valid;
} image_listed;
static bool image_read(struct session *s,const char *path,uint8_t *data,bool compare) {
    if(kui_vmu_library_path(path)) {
        uint8_t *check=compare?malloc(IMAGE_BYTES):data;
        if(!check) return fail(s,"Not enough RAM to check the virtual VMU");
        bool ok=kui_vmu_library_read(path,check,s->log,s->cancel)==KUI_VMU_LIBRARY_OK;
        if(!ok && !cancelled(s)) fail(s,"Virtual VMU changed or needs attention; refresh its listing");
        if(ok && compare && memcmp(check,data,IMAGE_BYTES))
            ok=fail(s,"Virtual VMU changed; refresh before extracting saves");
        if(compare) free(check);
        return ok;
    }
    FIL file;FRESULT r=f_open(&file,path,FA_READ);
    if(r!=FR_OK) return fail(s,"Cannot open the read-only VMD image");
    bool ok=f_size(&file)==IMAGE_BYTES;
    if(!ok) fail(s,"VMD must be exactly 131072 bytes (256 raw 512-byte blocks)");
    uint8_t buffer[4096];
    for(unsigned at=0;ok && at<IMAGE_BYTES;at+=sizeof(buffer)) {
        if(cancelled(s)) {ok=false;break;}
        UINT got=0;r=f_read(&file,compare?buffer:data+at,sizeof(buffer),&got);
        if(r!=FR_OK || got!=sizeof(buffer)) {ok=fail(s,"VMD read failed or image was truncated");break;}
        if(compare && memcmp(buffer,data+at,sizeof(buffer))) {ok=fail(s,"VMD image changed; refresh before extraction");break;}
    }
    if(f_close(&file)!=FR_OK) ok=fail(s,"Cannot close VMD image");
    return ok;
}
static bool image_proof(struct session *s,const char *path,const uint8_t *data) {
    if(kui_vmu_library_path(path)) return true; /* The library admitted the complete image and journal. */
    char proof_path[KUI_VMU_BACKUP_PATH_CAP+4];
    int n=snprintf(proof_path,sizeof(proof_path),"%s.crc",path);
    if(n<0 || n>=(int)sizeof(proof_path)) return fail(s,"VMD checksum path is too long");
    FILINFO info;FRESULT r=f_stat(proof_path,&info);
    if(r==FR_NO_FILE || r==FR_NO_PATH) {
        /* The reserved virtual recovery folder never contains external VMDs. */
        static const char prefix[]="0:" BACKUP_ROOT "/VS-";
        return strncmp(path,prefix,sizeof(prefix)-1u) || fail(s,"Recovery image checksum missing");
    }
    if(r!=FR_OK) return fail(s,"Cannot inspect VMD checksum record");
    uint8_t proof[32];
    if(!load_exact(s,proof_path,proof,sizeof(proof))) return false;
    if(memcmp(proof,"KUIVMD1\0",8) || le32(proof+8)!=IMAGE_BYTES ||
       le32(proof+12)!=kui_crc32(0,data,IMAGE_BYTES) || le32(proof+16) || le32(proof+20) || le32(proof+24) ||
       le32(proof+28)!=kui_crc32(0,proof,28))
        return fail(s,"VMD image or checksum record is damaged");
    return true;
}
static bool image_snapshot(struct session *,const uint8_t *,struct snapshot *);
int kui_vmu_predelete_archive(const struct kui_vmu_delete_preview *preview,char label[8],
                              kui_log_fn log,kui_cancel_fn cancel) {
    if(!label) return KUI_VMU_LIBRARY_ARGUMENT;
    label[0]=0;
    if(!preview || !preview->ready) return KUI_VMU_LIBRARY_INVALID;
    if(!preview->files) return KUI_VMU_LIBRARY_OK;
    struct kui_vmu_view scratch={0};
    struct session s={&scratch,log?log:quiet_log,cancel,NULL,NULL,0,0,true};
    /* Confirm the preview, including journal, save entry and assignments,
     * before allocating anything. The delete backend checks it again. */
    struct kui_vmu_delete_preview current;
    int result=kui_vmu_library_delete_preview(preview->path,preview->identity,
        preview->whole_card?NULL:preview->save_name,&current,log,cancel);
    if(result) return result;
    if(memcmp(&current,preview,sizeof(current))) return KUI_VMU_LIBRARY_INVALID;
    result=kui_vmu_library_check_allocation(cancel);
    if(result) return result;
    uint8_t *data=malloc(IMAGE_BYTES);
    if(!data) return KUI_VMU_LIBRARY_IO;
    result=kui_vmu_library_read(preview->path,data,log,cancel);
    if(result) {free(data);return result;}
    uint8_t digest[32],proof[32]={0};struct kui_sha256 hash;
    kui_sha256_init(&hash);kui_sha256_update(&hash,data,IMAGE_BYTES);kui_sha256_digest(&hash,digest);
    if(memcmp(digest,preview->image_sha256,32)) {free(data);return KUI_VMU_LIBRARY_INVALID;}
    /* A byte-perfect archive can still be browse-only. Require this build's
     * actual extraction parser to admit every save before risking the source. */
    struct snapshot *snap=malloc(sizeof(*snap));
    if(!snap) {free(data);return KUI_VMU_LIBRARY_IO;}
    bool usable=image_snapshot(&s,data,snap) && scratch.copy_ready && snap->count==preview->files;
    free(snap);
    if(!usable) {free(data);return KUI_VMU_LIBRARY_UNEXTRACTABLE;}
    char folder[KUI_DEST_JOB_CAP],path[KUI_DEST_PATH_CAP],sidecar[KUI_DEST_PATH_CAP];
    result=KUI_VMU_LIBRARY_IO;
    if(!new_folder_for(&s,folder,'V','S')) goto done;
    snprintf(path,sizeof(path),"%s/card.vmd",folder);
    snprintf(sidecar,sizeof(sidecar),"%s/card.vmd.crc",folder);
    memcpy(proof,"KUIVMD1",7);put32(proof+8,IMAGE_BYTES);put32(proof+12,kui_crc32(0,data,IMAGE_BYTES));
    put32(proof+28,kui_crc32(0,proof,28));
    if(!save_file(&s,sidecar,proof,sizeof(proof)) || !save_file(&s,path,data,IMAGE_BYTES) ||
       !verify_card_files(&s,path,sidecar,data,proof) || !image_proof(&s,path,data) || cancelled(&s)) goto done;
    memcpy(label,strrchr(folder,'/')+1,8);
    result=KUI_VMU_LIBRARY_OK;
done:
    free(data);
    return scratch.status.stopped?KUI_VMU_LIBRARY_CANCELLED:result;
}
static bool image_snapshot(struct session *s,const uint8_t *data,struct snapshot *snap) {
    memset(snap,0,sizeof(*snap));memcpy(snap->root,data+255*BLOCK_BYTES,BLOCK_BYTES);
    if(!snapshot_layout(s,snap)) return false;
    memcpy(snap->fat,data+le16(snap->root+70)*BLOCK_BYTES,BLOCK_BYTES);
    for(unsigned i=0;i<snap->directory_blocks;i++)
        memcpy(snap->directory+i*BLOCK_BYTES,data+(snap->directory_start-i)*BLOCK_BYTES,BLOCK_BYTES);
    if(!validate_snapshot(s,snap)) return false;
    bool copy_ready=true;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        /* Crazy Taxi 2 writes 0x10 on data saves. Show the entire card, but
         * keep the original metadata requirements for every save action. */
        if(entry[0]==0x33 && entry[1]==0x10 && entry[4]) copy_ready=false;
        else if((entry[1]!=0 && entry[1]!=0xff) || !entry[4])
            return fail(s,"VMD save has invalid copy flag or an empty filename");
    }
    s->out->copy_ready=copy_ready;
    return true;
}
void kui_vmu_image_run(const char *path,unsigned page,unsigned selected,unsigned action,
    struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!out) return;
    memset(out,0,sizeof(*out));out->page=page;
    struct session s={out,log?log:quiet_log,cancel,progress,NULL,0,1,true};
    struct snapshot *snap=NULL;uint8_t *data=NULL,*payload=NULL;
    struct vmu_volume volume={0};bool ok=false;
    if(!action) image_listed.valid=false;
    if(action>2 || !image_path(path)) {fail(&s,"Select a .vmd from the VMU backup browser");goto done;}
    if(action && (!image_listed.valid || strcmp(path,image_listed.path))) {
        fail(&s,"Browse this VMD image before extracting saves");goto done;
    }
    static const char recovery_root[]="0:" BACKUP_ROOT "/VS-";
    bool recovery=!strncmp(path,recovery_root,sizeof(recovery_root)-1u);
    if(!recovery && !collection_image_path(path)) {
        const char *origin=path+sizeof("0:" BACKUP_ROOT "/")-1;
        s.port=(unsigned)(origin[0]-'A');s.unit=(unsigned)(origin[1]-'0');
    }
    if(cancelled(&s)) goto done;
    if(!vmu_volume_open(&s,&volume,action!=0)) goto done;
    if(!vmu_sd_check(&image_listed.sd,&volume.storage,!action)) {
        image_listed.valid=false;
        fail(&s,"Image card changed or unreadable. Browse the image again.");goto done;
    }
    data=malloc(IMAGE_BYTES);snap=malloc(sizeof(*snap));
    if(!data || !snap) {fail(&s,"Not enough RAM for VMD image");goto done;}
    status(&s,"Reading and checking read-only VMD image...");
    if(!image_read(&s,path,data,false) || !image_read(&s,path,data,true) || !image_proof(&s,path,data) || !image_snapshot(&s,data,snap)) goto done;
    uint32_t crc=kui_crc32(0,data,IMAGE_BYTES);
    if(action && (!out->copy_ready || crc!=image_listed.crc)) {
        image_listed.valid=false;fail(&s,"VMD changed since browsing; refresh before extraction");goto done;
    }
    fill_view(&s,snap,page);image_descriptions(&s,snap,data);out->present=true;
    if(!action) {
        if(!out->copy_ready) {
            status(&s,"Copy flag 0x10 on this card. Extraction and deletion disabled.");
            ok=true;goto done;
        }
        strcpy(image_listed.path,path);image_listed.crc=crc;image_listed.valid=true;
        status(&s,"VMD image: %u saves, %u free blocks (read only)",snap->count,snap->free_blocks);ok=true;goto done;
    }
    if(!snap->count) {fail(&s,"The VMD image has no saves to extract");goto done;}
    if(action==1 && (page!=out->page || selected>=out->count)) {
        fail(&s,"Selected VMD save is no longer available");goto done;
    }
    unsigned first=action==1?page*KUI_VMU_ROWS+selected:0,end=action==1?first+1:snap->count;
    for(unsigned i=first;i<end;i++) out->status.total+=(uint64_t)le16(snap->directory+snap->entries[i]*32+24)*BLOCK_BYTES;
    if(kui_vmu_library_path(path) && kui_vmu_library_check_allocation(cancel)!=KUI_VMU_LIBRARY_OK) {
        if(!cancelled(&s)) fail(&s,"Virtual VMU allocation needs attention; no saves were extracted");
        goto done;
    }
    uint32_t exported[FILES_MAX];
    char folder[KUI_DEST_JOB_CAP];
    if(!(recovery?new_folder_for(&s,folder,'V','S'):new_folder(&s,folder))) goto done;
    for(unsigned i=first;i<end;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        unsigned blocks=le16(entry+24),at=le16(entry+2);size_t bytes=blocks*BLOCK_BYTES;
        status(&s,"Extracting %u/%u to verified SD save bundles...",i-first+1,end-first);
        payload=malloc(bytes);
        if(!payload) {fail(&s,"Not enough RAM for extracted VMU save");goto done;}
        for(unsigned n=0;n<blocks;n++) {memcpy(payload+n*BLOCK_BYTES,data+at*BLOCK_BYTES,BLOCK_BYTES);at=le16(snap->fat+at*2);}
        exported[i]=kui_crc32(0,payload,bytes);
        if(!image_read(&s,path,data,true) || !publish_save(&s,folder,entry,payload,i)) goto done;
        free(payload);payload=NULL;out->status.done+=bytes;
    }
    if(!image_read(&s,path,data,true) || !verify_exports(&s,folder,snap,first,end,exported)) goto done;
    static const uint8_t note[]="K-UI VMD save extraction completed. Original .vmd was read only.\n"
        "Each .vms + .dir + .crc bundle preserves complete payload and original metadata.\n"
        "All output files were synchronized and reread byte-for-byte with CRC checks.\n"
        "A .crc published before an interruption marks a complete individual save bundle.\n";
    char marker[KUI_DEST_PATH_CAP];snprintf(marker,sizeof(marker),"%s/complete.txt",folder);
    if(!save_file(&s,marker,note,sizeof(note)-1) || !verify_exports(&s,folder,snap,first,end,exported)) goto done;
    status(&s,"Extracted %u verified saves: %s",end-first,folder+2);ok=true;
done:
    free(payload);free(data);free(snap);
    if(!vmu_volume_close(&s,&volume)) {
        image_listed.valid=false;out->copy_ready=false;ok=false;
    }
    if(!ok) out->backup_path[0]=0;
    out->status.complete=ok;out->status.passed=ok;
    if(progress) progress(&out->status);
}

#include "vmu_collection.inc"

static void backup_source(struct collection_source *source,struct session *s) {
    source->session=s;source->functions=s->device->info.functions;
    memcpy(&source->info,&s->device->info,sizeof(source->info));
}
static bool capture_save_image(struct session *s,const struct snapshot *snap,
    struct snapshot *check,uint8_t *data) {
    struct collection_source source;backup_source(&source,s);
    struct kui_vmu_image_workspace *workspace=malloc(sizeof(*workspace));
    if(!workspace) return fail(s,"Not enough RAM for VMU saves image");
    struct kui_vmu_image_summary summary;
    bool ok=collection_capture(&source,snap,check,true,0u,data,workspace,&summary,false,true);
    if(ok) {
        s->out->bulk_total=s->out->bulk_completed=summary.files;
        s->log("VMU saves image: %u files, %u blocks; rebuilt card, unused flash not copied",
            summary.files,summary.used_blocks);
    }
    free(workspace);return ok;
}
/* The individual-file backup uses the same complete-save acquisition and
 * recovery checks without repacking, preserving its original .dir bytes. */
static bool capture_backup_save(struct session *s,const struct snapshot *snap,
    struct snapshot *check,const uint8_t *entry,uint8_t *data) {
    struct collection_source source;backup_source(&source,s);
    struct kui_vmu_image_file file={.payload=data,.bytes=(size_t)le16(entry+24u)*BLOCK_BYTES};
    memcpy(file.entry,entry,sizeof(file.entry));
    uint32_t *pins=malloc((size_t)le16(entry+24u)*sizeof(*pins));
    if(!pins) return fail(s,"Not enough RAM for VMU save verification");
    bool ok=collection_check_snapshot(&source,snap,check) &&
        collection_payloads(&source,snap,check,&file,1u,false,pins,false) &&
        collection_check_snapshot(&source,snap,check) &&
        collection_payloads(&source,snap,check,&file,1u,true,pins,true) &&
        collection_check_snapshot(&source,snap,check) &&
        collection_file_pins(&source,&file,1u,file.payload,pins,"retained");
    free(pins);return ok;
}

/* A card with unchanged metadata can still return different save bytes
 * during staging. Under the VMU lock, match every block against the pinned
 * backup, then verify that the original chain and directory still apply. */
static bool source_matches_locked(struct session *s,const struct snapshot *snap,struct snapshot *check,
                                  const uint8_t entry[32],const uint8_t *data,uint32_t pinned_crc) {
    unsigned block=le16(entry+2),count=le16(entry+24);
    uint8_t bytes[BLOCK_BYTES];uint32_t crc=0;
    for(unsigned i=0;i<count;i++) {
        if(!read_block(s,block,bytes)) return false;
        if(memcmp(bytes,data+i*BLOCK_BYTES,BLOCK_BYTES))
            return fail(s,"Source save changed during backup. Refresh the VMU.");
        crc=kui_crc32(crc,bytes,BLOCK_BYTES);
        block=le16(snap->fat+block*2);
    }
    if(crc!=pinned_crc) return fail(s,"Source save checksum changed during backup. Refresh the VMU.");
    if(!read_snapshot(s,check)) return false;
    return snapshots_equal(snap,check) || fail(s,"Source VMU changed during backup. Refresh the VMU.");
}
static bool copy_source_matches(struct session *s,const struct snapshot *snap,struct snapshot *check,
                                const uint8_t entry[32],const uint8_t *data,uint32_t pinned_crc) {
    if(vmufs_mutex_lock()!=0) return fail(s,"Cannot lock VMU source");
    bool ok=source_matches_locked(s,snap,check,entry,data,pinned_crc);
    if(vmufs_mutex_unlock()!=0) return fail(s,"Cannot unlock VMU source");
    return ok;
}
static bool delete_write(struct session *s,const struct snapshot *original,
                         struct snapshot *check,unsigned entry_index,const uint8_t *data,uint32_t pinned_crc) {
    vmu_root_t root;uint16_t fat[256];
    vmu_dir_t *dir=malloc(original->directory_blocks*BLOCK_BYTES);
    if(!dir) return fail(s,"Not enough RAM for VMU delete metadata");
    memcpy(&root,original->root,sizeof(root));memcpy(fat,original->fat,sizeof(fat));
    memcpy(dir,original->directory,original->directory_blocks*BLOCK_BYTES);
    bool ok=false,locked=false,metadata_started=false;kui_cancel_fn old_cancel=s->cancel;
    if(vmufs_mutex_lock()!=0) {fail(s,"Cannot lock VMU deletion");goto done;}
    locked=true;
    status(s,"Checking backed-up save before deletion. Keep VMU connected.");
    if(!source_matches_locked(s,original,check,original->directory+entry_index*32,data,pinned_crc)) goto done;
    unsigned at=dir[entry_index].firstblk,blocks=dir[entry_index].filesize;
    for(unsigned i=0;i<blocks;i++) {unsigned next=fat[at];fat[at]=0xfffc;at=next;}
    memset(&dir[entry_index],0,sizeof(dir[entry_index]));dir[entry_index].dirty=1;
    if(cancelled(s) || !same_device(s)) goto done;
    s->cancel=NULL;metadata_started=true;
    if(vmufs_dir_write(s->device,&root,dir)!=0 || !same_device(s)) {
        fail(s,"VMU delete directory commit failed; card is unverified, retain the SD backup");goto done;
    }
    if(!metadata_matches(s,check,original,original->fat,dir)) {
        fail(s,"VMU changed at directory commit; card is unverified, blocks were not released");goto done;
    }
    if(vmufs_fat_write(s->device,&root,fat)!=0 || !same_device(s)) {
        fail(s,"VMU delete FAT commit failed; card is unverified, retain the SD backup");goto done;
    }
    if(!metadata_matches(s,check,original,fat,dir)) {
        fail(s,"VMU delete metadata readback differs; card is unverified");goto done;
    }
    s->out->status.done=s->out->status.total;ok=true;
done:
    s->cancel=old_cancel;
    if(locked && vmufs_mutex_unlock()!=0) {fail(s,"Cannot unlock VMU deletion");ok=false;}
    if(metadata_started && !ok) s->log("VMU DELETE UNVERIFIED: metadata commit began; retain backup and inspect card; do not automatically retry");
    free(dir);return ok;
}
static void managed_run(bool copy,unsigned source_slot,unsigned page,unsigned selected,unsigned destination_slot,
                        bool commit,struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!out) return;
    memset(out,0,sizeof(*out));out->slot=copy?destination_slot:source_slot;
    struct session source={out,log?log:quiet_log,cancel,progress,NULL,source_slot/2,source_slot%2+1,false};
    struct session target={out,log?log:quiet_log,cancel,progress,NULL,destination_slot/2,destination_slot%2+1,false};
    struct snapshot *snap=NULL,*check=NULL,*destination=NULL;uint8_t *data=NULL;
    struct vmu_volume volume={0};bool ok=false;
    bool previewed=consume_preview(PREVIEW_MANAGED);
    if(source_slot>=8 || destination_slot>=8 || (copy && source_slot==destination_slot)) {
        fail(&source,"Choose valid, different VMU source and destination slots");goto done;
    }
    if(commit && (!previewed || managed_preview.copy!=copy ||
       managed_preview.source_slot!=source_slot || managed_preview.destination_slot!=destination_slot ||
       managed_preview.page!=page || managed_preview.selected!=selected)) {
        fail(&source,"Preview the selected save and destination before confirming");goto done;
    }
    if(cancelled(&source)) goto done;
    source.device=maple_enum_dev((int)source.port,(int)source.unit);
    if(!source.device || !source.device->valid || !(source.device->info.functions&MAPLE_FUNC_MEMCARD)) {
        fail(&source,"No VMU in the selected source slot");goto done;
    }
    if(!listed[source_slot].valid || listed[source_slot].device!=source.device || listed[source_slot].page!=page) {
        fail(&source,"Refresh the source VMU list before selecting this save");goto done;
    }
    snap=malloc(sizeof(*snap));check=malloc(sizeof(*check));
    if(!snap || !check) {fail(&source,"Not enough RAM for VMU managed operation");goto done;}
    if(!locked_snapshot(&source,snap) || !healthy_metadata(&source,snap)) goto done;
    if(snap->fingerprint!=listed[source_slot].fingerprint) {
        listed[source_slot].valid=false;fail(&source,"Source VMU changed since listing; refresh the list");goto done;
    }
    if(page>UINT32_MAX/KUI_VMU_ROWS || selected>=KUI_VMU_ROWS ||
       (uint64_t)page*KUI_VMU_ROWS+selected>=snap->count) {
        fail(&source,"Selected VMU save is no longer available");goto done;
    }
    unsigned index=page*KUI_VMU_ROWS+selected,entry_index=snap->entries[index];
    const uint8_t *entry=snap->directory+entry_index*32;
    if(!entry[4] || (entry[1]!=0 && entry[1]!=0xff)) {
        fail(&source,"Save metadata cannot be restored by K-UI; managed operation refused");goto done;
    }
    size_t length=(size_t)le16(entry+24)*BLOCK_BYTES;
    data=malloc(length);if(!data) {fail(&source,"Not enough RAM for VMU save verification");goto done;}
    if(!read_save(&source,snap,entry,data) || !check_snapshot(&source,snap,check)) goto done;
    uint32_t crc=kui_crc32(0,data,length);
    if(copy) {
        target.device=maple_enum_dev((int)target.port,(int)target.unit);
        if(!target.device || target.device==source.device || !target.device->valid || !(target.device->info.functions&MAPLE_FUNC_MEMCARD)) {
            fail(&target,"No different VMU in the selected destination slot");goto done;
        }
        destination=malloc(sizeof(*destination));
        if(!destination) {fail(&target,"Not enough RAM for destination VMU metadata");goto done;}
        if(!locked_snapshot(&target,destination) || !fits_destination(&target,destination,entry)) goto done;
    }
    out->present=true;out->count=1;out->total=copy?destination->count:snap->count;
    out->free_blocks=copy?destination->free_blocks:snap->free_blocks;
    display_name(out->entries[0].name,entry);out->entries[0].bytes=(uint32_t)length;out->status.total=length;
    if(!commit) {
        managed_preview.source_device=source.device;managed_preview.destination_device=copy?target.device:source.device;
        managed_preview.source_fingerprint=snap->fingerprint;
        managed_preview.destination_fingerprint=copy?destination->fingerprint:snap->fingerprint;
        managed_preview.payload_crc=crc;managed_preview.source_slot=source_slot;managed_preview.destination_slot=destination_slot;
        managed_preview.page=page;managed_preview.selected=selected;managed_preview.copy=copy;
        out->copy_ready=copy;out->delete_ready=!copy;
        if(copy) status(&source,"Copy %s: %u blocks, %c%u to %c%u? Source stays.",out->entries[0].name,(unsigned)(length/BLOCK_BYTES),
            'A'+source.port,source.unit,'A'+target.port,target.unit);
        else status(&source,"Back up then delete %s: %u blocks on %c%u?",out->entries[0].name,(unsigned)(length/BLOCK_BYTES),'A'+source.port,source.unit);
        ok=true;goto done;
    }
    bool matches=managed_preview.source_device==source.device && managed_preview.source_fingerprint==snap->fingerprint &&
        managed_preview.payload_crc==crc && (!copy || (managed_preview.destination_device==target.device &&
        managed_preview.destination_fingerprint==destination->fingerprint));
    if(!matches) {fail(&source,"VMU or save bytes changed since preview; preview again");goto done;}
    if(!vmu_volume_open(&source,&volume,true)) goto done;
    char folder[KUI_DEST_JOB_CAP],metadata[KUI_DEST_PATH_CAP];
    if(!new_folder(&source,folder) || !publish_save(&source,folder,entry,data,index)) goto done;
    snprintf(metadata,sizeof(metadata),"%s/before-%s.bin",folder,copy?"copy-source":"delete");
    if(!save_file(&source,metadata,(const uint8_t *)snap,2*BLOCK_BYTES+snap->directory_blocks*BLOCK_BYTES)) goto done;
    if(copy) {
        snprintf(metadata,sizeof(metadata),"%s/before-copy-destination.bin",folder);
        if(!save_file(&target,metadata,(const uint8_t *)destination,2*BLOCK_BYTES+destination->directory_blocks*BLOCK_BYTES)) goto done;
    }
    if(!verify_bundle(&source,out->backup_path,entry,data,crc) || !check_snapshot(&source,snap,check) ||
       !vmu_volume_close(&source,&volume)) goto done;
    source.log("VMU %s backup=%s source=%c%u name=%s bytes=%u CRC32=%08" PRIx32,
        copy?"copy":"delete",out->backup_path+2,'A'+source.port,source.unit,out->entries[0].name,(unsigned)length,crc);
    if(copy) {
        if(!copy_source_matches(&source,snap,check,entry,data,crc)) goto done;
        listed[destination_slot].valid=false;
        if(!restore_write(&target,destination,check,entry,data,NULL)) goto done;
        out->free_blocks=check->free_blocks;
        status(&source,"Copied %s to %c%u; every byte verified",out->entries[0].name,'A'+target.port,target.unit);
        source.log("VMU copy verified destination=%c%u; source and SD backup retained",'A'+target.port,target.unit);
    } else {
        listed[source_slot].valid=false;
        if(!delete_write(&source,snap,check,entry_index,data,crc)) goto done;
        out->free_blocks=check->free_blocks;
        status(&source,"Deleted %s from %c%u; verified SD backup retained",out->entries[0].name,'A'+source.port,source.unit);
        source.log("VMU delete verified: %u blocks freed, restore source=%s",(unsigned)(length/BLOCK_BYTES),out->backup_path+2);
    }
    ok=true;
done:
    free(data);free(snap);free(check);free(destination);
    if(!vmu_volume_close(&source,&volume)) ok=false;
    if(!ok) out->copy_ready=out->delete_ready=false;
    out->status.complete=ok;out->status.passed=ok;
    if(ok && !commit) pending_preview=PREVIEW_MANAGED;
    if(progress) progress(&out->status);
}
void kui_vmu_delete_run(unsigned slot,unsigned page,unsigned selected,bool commit,
    struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    managed_run(false,slot,page,selected,slot,commit,out,log,cancel,progress);
}
void kui_vmu_copy_run(unsigned source_slot,unsigned page,unsigned selected,unsigned destination_slot,bool commit,
    struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    managed_run(true,source_slot,page,selected,destination_slot,commit,out,log,cancel,progress);
}

/* Bulk copy is independently authored around the same guarded transaction as
 * selected-save copy. The whole source fits within one normal VMU's data area;
 * all verified SD bundles exist before any destination metadata is changed. */
static struct {
    maple_device_t *source_device,*destination_device;
    struct snapshot source,destination;
    uint32_t payload_crc[FILES_MAX];
    uint64_t bytes;
    unsigned source_slot,destination_slot;
} copy_all_preview;
static bool bulk_metadata(struct session *s,const struct snapshot *snap) {
    if(!healthy_metadata(s,snap)) return false;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        if(!entry[4] || (entry[1]!=0 && entry[1]!=0xff))
            return fail(s,"VMU save metadata cannot be copied safely; batch refused");
    }
    return true;
}
static bool bulk_preflight(struct session *source,struct session *target,
                           const struct snapshot *snap,const struct snapshot *destination) {
    if(!bulk_metadata(source,snap) || !bulk_metadata(target,destination)) return false;
    unsigned blocks=0,conflicts=0;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;blocks+=le16(entry+24);
        if(entry[0]==0xcc && !fits_destination(target,destination,entry)) return false;
        for(unsigned j=0;j<destination->count;j++)
            if(!strncmp((const char *)entry+4,(const char *)destination->directory+destination->entries[j]*32+4,12)) ++conflicts;
    }
    if(conflicts) {
        char message[112];snprintf(message,sizeof(message),"Copy all refused: %u filename conflicts; destination unchanged",conflicts);
        return fail(target,message);
    }
    if(blocks>destination->free_blocks) return fail(target,"Not enough free destination blocks for the entire batch");
    if(snap->count>destination->directory_blocks*16-destination->count)
        return fail(target,"Not enough free destination directory entries for the entire batch");
    return true;
}
static bool bulk_payloads(struct session *s,const struct snapshot *snap,struct snapshot *check,
                          uint8_t *data,uint8_t *scratch,bool compare,uint32_t crc[FILES_MAX]) {
    size_t at=0;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        size_t bytes=(size_t)le16(entry+24)*BLOCK_BYTES;
        if(!read_save(s,snap,entry,compare?scratch:data+at)) return false;
        if(compare && memcmp(scratch,data+at,bytes)) return fail(s,"Source save bytes changed; copy all stopped");
        if(!compare) crc[i]=kui_crc32(0,data+at,bytes);
        at+=bytes;
    }
    return check_snapshot(s,snap,check);
}
static bool bulk_bundle_path(struct session *s,const char *folder,const uint8_t entry[32],
                             unsigned index,char path[KUI_VMU_BACKUP_PATH_CAP]) {
    char base[32];filename(base,entry,index);
    int n=snprintf(path,KUI_VMU_BACKUP_PATH_CAP,"%s/%s.vms",folder,base);
    return (n>=0 && n<(int)KUI_VMU_BACKUP_PATH_CAP) || fail(s,"Bulk backup path is too long");
}
static bool bulk_verify_archives(struct session *s,const char *folder,const struct snapshot *snap,
                                 const uint8_t *data,const uint32_t *crc) {
    size_t at=0;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        char path[KUI_VMU_BACKUP_PATH_CAP];
        if(!bulk_bundle_path(s,folder,entry,i,path) || !verify_bundle(s,path,entry,data+at,crc[i])) return false;
        at+=(size_t)le16(entry+24)*BLOCK_BYTES;
    }
    return true;
}
/* Each SCI2 destination commit requires a checked SD release first.
 * Reopen only when another metadata snapshot or the final marker is due.
 * Never continue this batch on a newly inserted card. */
static bool bulk_reopen(struct session *s,struct vmu_volume *volume,struct vmu_sd_pin *pin) {
    if(!pin->sci2) return true;
    if(cancelled(s) || !vmu_volume_open(s,volume,true)) return false;
    return vmu_sd_check(pin,&volume->storage,false) ||
           fail(s,"Backup SD card changed or unreadable. Copy stopped.");
}
void kui_vmu_copy_all_run(unsigned source_slot,unsigned destination_slot,bool commit,
    struct kui_vmu_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!out) return;
    memset(out,0,sizeof(*out));out->slot=source_slot;
    struct session source={out,log?log:quiet_log,cancel,progress,NULL,source_slot/2,source_slot%2+1,false};
    struct session target={out,log?log:quiet_log,cancel,progress,NULL,destination_slot/2,destination_slot%2+1,false};
    struct snapshot *snap=NULL,*destination=NULL,*check=NULL;
    uint8_t *data=NULL,*scratch=NULL;uint32_t crc[FILES_MAX]={0};
    struct vmu_volume volume={0};bool ok=false,preview_matches=false;
    uint64_t verified_bytes=0;char folder[KUI_DEST_JOB_CAP]={0};
    bool previewed=consume_preview(PREVIEW_BULK);
    if(source_slot>=8 || destination_slot>=8 || source_slot==destination_slot) {
        fail(&source,"Choose valid, different source and destination VMUs");goto done;
    }
    if(commit) {
        preview_matches=previewed && copy_all_preview.source_slot==source_slot &&
            copy_all_preview.destination_slot==destination_slot;
        if(!preview_matches) {fail(&source,"Preview the entire batch and both VMUs before confirming");goto done;}
        out->bulk_total=out->bulk_remaining=copy_all_preview.source.count;out->status.total=copy_all_preview.bytes;
    }
    if(cancelled(&source)) goto done;
    source.device=maple_enum_dev((int)source.port,(int)source.unit);
    target.device=maple_enum_dev((int)target.port,(int)target.unit);
    if(!source.device || !source.device->valid || !(source.device->info.functions&MAPLE_FUNC_MEMCARD)) {
        fail(&source,"No VMU in the selected source slot");goto done;
    }
    if(!target.device || target.device==source.device || !target.device->valid || !(target.device->info.functions&MAPLE_FUNC_MEMCARD)) {
        fail(&target,"No different VMU in the selected destination slot");goto done;
    }
    snap=malloc(sizeof(*snap));destination=malloc(sizeof(*destination));check=malloc(sizeof(*check));
    if(!snap || !destination || !check) {fail(&source,"Not enough RAM for bulk VMU metadata");goto done;}
    if(!locked_snapshot(&source,snap)) goto done;
    fill_view(&source,snap,0);out->present=true;
    if(!commit) out->bulk_total=out->bulk_remaining=snap->count;
    if(!snap->count) {fail(&source,"Source VMU has no saves to copy");goto done;}
    size_t length=0,largest=0;
    for(unsigned i=0;i<snap->count;i++) {
        size_t bytes=(size_t)le16(snap->directory+snap->entries[i]*32+24)*BLOCK_BYTES;
        length+=bytes;if(bytes>largest) largest=bytes;
    }
    if(!commit) out->status.total=length;
    if(!locked_snapshot(&target,destination) || !bulk_preflight(&source,&target,snap,destination)) goto done;
    out->free_blocks=destination->free_blocks;
    data=malloc(length);scratch=malloc(largest);
    if(!data || !scratch) {fail(&source,"Not enough RAM for complete VMU batch payloads");goto done;}
    status(&source,"Reading all %u source saves before copying...",snap->count);
    if(!bulk_payloads(&source,snap,check,data,scratch,false,crc) || !check_snapshot(&target,destination,check)) goto done;
    if(!commit) {
        copy_all_preview.source_device=source.device;copy_all_preview.destination_device=target.device;
        copy_all_preview.source=*snap;copy_all_preview.destination=*destination;
        memcpy(copy_all_preview.payload_crc,crc,sizeof(crc));copy_all_preview.bytes=length;
        copy_all_preview.source_slot=source_slot;copy_all_preview.destination_slot=destination_slot;
        out->copy_ready=true;
        status(&source,"Copy all %u saves (%u blocks), %c%u to %c%u? Source stays.",snap->count,(unsigned)(length/BLOCK_BYTES),
            'A'+source.port,source.unit,'A'+target.port,target.unit);ok=true;goto done;
    }
    if(copy_all_preview.source_device!=source.device || copy_all_preview.destination_device!=target.device ||
       !snapshots_equal(snap,&copy_all_preview.source) || !snapshots_equal(destination,&copy_all_preview.destination) ||
       memcmp(crc,copy_all_preview.payload_crc,sizeof(crc))) {
        fail(&source,"Source, destination or save bytes changed since preview; preview again");goto done;
    }
    struct vmu_sd_pin sd={0};
    if(!vmu_volume_open(&source,&volume,true)) goto done;
    if(!vmu_sd_check(&sd,&volume.storage,true)) {
        fail(&source,"Cannot verify backup SD card. Copy stopped.");goto done;
    }
    if(!new_folder(&source,folder)) goto done;
    size_t at=0;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        status(&source,"Staging verified SD backup %u/%u; VMUs unchanged...",i+1,snap->count);
        if(!check_snapshot(&source,snap,check) || !same_device(&target) ||
           !publish_save(&source,folder,entry,data+at,i)) goto done;
        at+=(size_t)le16(entry+24)*BLOCK_BYTES;
    }
    char metadata[KUI_DEST_PATH_CAP];
    snprintf(metadata,sizeof(metadata),"%s/before-copy-all-source.bin",folder);
    if(!save_file(&source,metadata,(const uint8_t *)snap,2*BLOCK_BYTES+snap->directory_blocks*BLOCK_BYTES) ||
       !bulk_payloads(&source,snap,check,data,scratch,true,crc) || !check_snapshot(&target,destination,check)) goto done;
    if(!bulk_verify_archives(&source,folder,snap,data,crc)) goto done;
    source.log("VMU COPY ALL staged %u verified backups at %s; source=%c%u destination=%c%u",snap->count,folder+2,
        'A'+source.port,source.unit,'A'+target.port,target.unit);
    at=0;listed[destination_slot].valid=false;
    for(unsigned i=0;i<snap->count;i++) {
        const uint8_t *entry=snap->directory+snap->entries[i]*32;
        size_t bytes=(size_t)le16(entry+24)*BLOCK_BYTES;
        status(&source,"Copy all: %u/%u verified; preparing save %u...",out->bulk_completed,out->bulk_total,i+1);
        if(cancelled(&source) || !check_snapshot(&source,snap,check) || !check_snapshot(&target,destination,check)) goto done;
        if(!fits_destination(&target,destination,entry)) goto done;
        if(i && !bulk_reopen(&source,&volume,&sd)) goto done;
        snprintf(metadata,sizeof(metadata),"%s/before-copy-%03u-destination.bin",folder,i+1);
        if(!save_file(&target,metadata,(const uint8_t *)destination,2*BLOCK_BYTES+destination->directory_blocks*BLOCK_BYTES)) goto done;
        char bundle[KUI_VMU_BACKUP_PATH_CAP];
        if(!bulk_bundle_path(&source,folder,entry,i,bundle) ||
           !verify_bundle(&source,bundle,entry,data+at,crc[i]) ||
           (sd.sci2 && !vmu_volume_close(&source,&volume)) ||
           !copy_source_matches(&source,snap,check,entry,data+at,crc[i])) goto done;
        strcpy(out->backup_path,bundle);
        if(!restore_write(&target,destination,check,entry,data+at,&out->bulk_unverified)) goto done;
        *destination=*check;verified_bytes+=bytes;out->status.done=verified_bytes;
        ++out->bulk_completed;out->bulk_remaining=out->bulk_total-out->bulk_completed;out->free_blocks=destination->free_blocks;
        char name[16];display_name(name,entry);
        source.log("VMU COPY ALL verified %u/%u name=%s backup=%s",out->bulk_completed,out->bulk_total,name,bundle+2);
        at+=bytes;
    }
    if(!bulk_payloads(&source,snap,check,data,scratch,true,crc) || !check_snapshot(&target,destination,check)) goto done;
    static const uint8_t note[]="K-UI copy-all completed. Every destination save was reread and verified.\n"
        "The source VMU and preexisting destination saves were retained; verified SD backups remain.\n";
    char marker[KUI_DEST_PATH_CAP];snprintf(marker,sizeof(marker),"%s/complete.txt",folder);
    /* Publishing the last SD file may affect earlier entries. Keep the
     * verified destination count, but do not promise a usable archive. */
    if(!bulk_reopen(&source,&volume,&sd) ||
       !save_file(&target,marker,note,sizeof(note)-1) ||
       !bulk_verify_archives(&source,folder,snap,data,crc)) goto done;
    status(&source,"Copied all %u saves to %c%u; every byte verified",out->bulk_total,'A'+target.port,target.unit);ok=true;
done:
    if(!vmu_volume_close(&source,&volume)) ok=false;
    free(data);free(scratch);free(snap);free(destination);free(check);
    out->status.done=verified_bytes;
    out->bulk_remaining=out->bulk_total-out->bulk_completed;
    if(!ok) {
        out->copy_ready=false;
        if(commit && preview_matches) {
            char reason[sizeof(out->status.message)];strcpy(reason,out->status.message);
            status(&source,"Copy all: %u verified, %u remaining, %u unverified. %.56s",out->bulk_completed,
                out->bulk_remaining,out->bulk_unverified?1u:0u,reason);
            source.log("VMU COPY ALL stopped: verified=%u remaining=%u unverified=%u; %s",out->bulk_completed,
                out->bulk_remaining,out->bulk_unverified?1u:0u,reason);
        }
    }
    out->status.complete=out->status.passed=ok;
    if(ok && !commit) pending_preview=PREVIEW_BULK;
    if(progress) progress(&out->status);
}
