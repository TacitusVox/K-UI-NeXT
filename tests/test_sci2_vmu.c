/* SPDX-License-Identifier: GPL-3.0-only */
/* Reuse only synthetic Maple cards, disk callbacks and byte-level oracles.
 * Real production VMU operations own the real native gate and filesystem.
 * The SCI2 boundary simulates a live card, including same-size replacements. */
#define main vmu_fixture_main
#include "test_vmu_app.c"
#undef main
#include "storage_session.h"
#include "sci2_gate.h"
#include "sci2_native.h"
#include "sci_audit.h"
#include "sci_sd_bus.h"
#include "kui/cd_audio.h"
#include "kui/music.h"
#include "kui/vmu_backing.h"
#include "diskio.h"

static struct {
    unsigned cid,pin,passes,streams,grants,releases;
    bool active,stream,writable,quarantine,failed,guard;
} sd;

void kui_log(const char *format,...) {(void)format;}
bool kui_cancelled(void) {return cancelled();}
bool kui_cd_audio_owns_drive(void) {return false;}
bool kui_disc_reset_required(void) {return false;}
bool kui_disc_read_pending(void *ctx) {assert(!ctx);return false;}
void kui_music_status_copy(struct kui_music_status *m) {*m=(struct kui_music_status){0};}
void kui_music_pause(void) {assert(0);}
void kui_music_resume(void) {assert(0);}
bool kui_sci_sd_faulted(void) {return false;}
const char *kui_sci_sd_release_problem(void) {assert(0);return "legacy release";}
bool kui_sd_card_identity(struct kui_vmu_sd_identity *id) {(void)id;assert(0);return false;}
unsigned kui_storage_selected(void) {return KUI_STORAGE_SCI;}
unsigned kui_storage_active(void) {return KUI_STORAGE_SCI;}
bool kui_sci_audit_idle(void) {return !connects && !disconnects;}
enum kui_sci_route kui_sci_native_route(void) {return KUI_SCI_ROUTE_NATIVE;}
void kui_sci_native_detected(void) {}
void kui_sci_native_select(void) {}
bool kui_sci_native_try_ide(void) {assert(0);return false;}
bool kui_sci2_active(void) {return sd.active;}
bool kui_sci2_quarantined(void) {return sd.quarantine;}

static struct kui_vmu_sd_identity identity(void) {
    return (struct kui_vmu_sd_identity){.cid={12,(uint8_t)sd.cid},.sectors=image_blocks,.high_capacity=true};
}
bool kui_sci2_card_identity(struct kui_vmu_sd_identity *out) {
    assert(sd.active && out);
    if(sd.pin!=sd.cid) sd.failed=true;
    if(sd.failed) return false;
    *out=identity();
    return true;
}
static int native_read(void *ctx,uint32_t lba,size_t count,uint8_t *dst) {
    assert(sd.active && kui_block_range(lba,count,image_blocks));
    if(sd.failed || read_image(ctx,lba,count,dst)) {sd.failed=true;return -1;}
    if(is("delete-sample") && sd.stream && !lba && count==64) {
        injected=true;dst[512*count-1]^=1;
    }
    if(is("delete-swap") && !injected && payload_seen && contains_payload(dst,count)) {
        /* Same filesystem and bytes. Only the live identity changed. */
        injected=true;++sd.cid;
    }
    return 0;
}
void kui_sci2_guard_vmu_writes(void) {
    assert(sd.active && sd.stream && sd.writable);
    sd.guard=true;
}
static int native_write(void *ctx,uint32_t lba,size_t count,const uint8_t *src) {
    assert(sd.active && sd.stream && sd.writable && kui_block_range(lba,count,image_blocks));
    assert(sd.guard);
    if(is("restore-write-swap") && !injected) {injected=true;++sd.cid;}
    if(sd.pin!=sd.cid || sd.failed || write_image(ctx,lba,count,src)) {sd.failed=true;return -1;}
    return 0;
}
static int native_sync(void *ctx) {
    assert(sd.active && sd.stream && sd.writable);
    if(sd.failed || sync_image(ctx)) {sd.failed=true;return -1;}
    return 0;
}
static void open_protected(bool stream) {
    assert(!sd.active && !sd.quarantine);
    sd.active=true;sd.stream=stream;sd.guard=sd.failed=sd.writable=false;sd.pin=sd.cid;
    uint8_t sector[512];struct kui_volume view;
    struct kui_media_ops ro={.blocks=blocks,.read=native_read};
    assert(!native_read(NULL,0,1,sector) && kui_select_volume(sector,image_blocks,&view));
    assert(kui_media_boot_view(&ro,&view));
}
bool kui_sci2_discover(struct kui_vmu_sd_identity *id) {
    if(is("bulk-swap-after-one") && !injected && bulk_dir_commits==1) {
        injected=true;++sd.cid;
    }
    ++sd.passes;open_protected(false);*id=identity();return true;
}
bool kui_sci2_native_stream(const struct kui_vmu_sd_identity *id,bool media_mode) {
    (void)media_mode;
    struct kui_vmu_sd_identity current=identity();
    assert(id->sectors==image_blocks && !memcmp(id->cid,current.cid,sizeof(current.cid)));
    ++sd.streams;open_protected(true);return true;
}
bool kui_sci2_native_enable_write(void) {
    assert(sd.active && sd.stream && !sd.writable && !sd.failed);
    const struct kui_media_ops rw={NULL,blocks,native_read,native_write,native_sync};
    sd.writable=true;++sd.grants;kui_media_set(&rw);return true;
}
bool kui_sci2_close(void) {
    assert(sd.active);
    if(sd.writable && !sd.failed) (void)native_sync(NULL);
    if(sd.writable && (is("delete-release") || is("restore-release") || is("bulk-release") ||
       (is("bulk-release-after-one") && bulk_dir_commits==1))) {
        injected=true;sd.quarantine=true;
    }
    kui_media_set(NULL);sd.active=false;++sd.releases;
    return !sd.quarantine && !sd.failed && sd.pin==sd.cid;
}

/* Every physical Maple write must follow a successful SD release. */
static void before_maple(void) {
    assert(!sd.active && !sd.quarantine && !sd.failed && !kui_storage_session_owned());
    assert(sd.grants && sd.pin==sd.cid && !kui_sci2_storage_blocked() && (disk_status(0)&STA_NOINIT));
}
int __real_vmu_block_write(maple_device_t *,uint16_t,const uint8_t *);
int __wrap_vmu_block_write(maple_device_t *device,uint16_t block,const uint8_t *data) {
    before_maple();return __real_vmu_block_write(device,block,data);
}
int __real_vmufs_fat_write(maple_device_t *,vmu_root_t *,uint16_t *);
int __wrap_vmufs_fat_write(maple_device_t *device,vmu_root_t *root,uint16_t *fat) {
    before_maple();return __real_vmufs_fat_write(device,root,fat);
}
int __real_vmufs_dir_write(maple_device_t *,vmu_root_t *,vmu_dir_t *);
int __wrap_vmufs_dir_write(maple_device_t *device,vmu_root_t *root,vmu_dir_t *dir) {
    before_maple();return __real_vmufs_dir_write(device,root,dir);
}

static void backup(void) {
    struct kui_vmu_view out;
    setup(1);memcpy(original_card,card,sizeof(card));
    kui_vmu_app_run(0,0,0,0,&out,log_line,cancelled,progress);assert(out.status.passed);
    kui_vmu_app_run(1,0,0,0,&out,log_line,cancelled,progress);
    assert(out.status.passed && !vmu_writes && !memcmp(original_card,card,sizeof(card)));
    assert(sd.grants==1 && writes && !sd.active);
    FATFS fs;mount_image(&fs);verify_save(0);verify_preserved();assert(f_mount(NULL,"0:",0)==FR_OK);
}

static void cold_restore(const char *mode) {
    /* The saved image from the previous process is the only shared state.
     * Reconstruct expected bytes independently from the fixed source recipe. */
    setup(1);uint8_t expected[1024];memcpy(expected,card[0],sizeof(expected));
    memset(card[253]+4,0,12);memcpy(card[253]+4,"KEEP",4);card[0][22]^=0x70;
    memcpy(original_card,card,sizeof(card));
    struct kui_vmu_backup_view list;
    kui_vmu_backups_run(0,&list,log_line,cancelled,progress);
    assert(list.status.passed && list.count==1);
    const char *path=list.entries[0].path;
    struct kui_vmu_view out;
    kui_vmu_restore_run(path,0,false,&out,log_line,cancelled,progress);
    assert(out.status.passed && out.restore_ready && !writes && !sd.grants && !vmu_writes);
    fault=mode;
    if(is("restore-swap")) ++sd.cid;
    kui_vmu_restore_run(path,0,true,&out,log_line,cancelled,progress);
    assert(!out.restore_ready && !sd.active);
    if(is("restore")) {
        assert(out.status.passed && out.status.done==sizeof(expected) && vmu_writes==4);
        assert(!memcmp(card[0],original_card[0],1024) && !memcmp(card[253],original_card[253],32));
        assert(!memcmp(card[199],expected,512) && !memcmp(card[198],expected+512,512));
        assert(!memcmp(card[253]+36,"SAVE00",6));
    } else {
        assert(!out.status.passed && out.status.errors && !vmu_writes);
        assert(!memcmp(card,original_card,sizeof(card)));
        if(is("restore-swap")) assert(!writes);
        if(is("restore-write-swap")) assert(injected && !writes);
        if(is("restore-release")) assert(sd.quarantine && injected);
        if(is("restore-sd-sync-fail")) assert(injected && writes);
        kui_vmu_restore_run(path,0,true,&out,log_line,cancelled,progress);
        assert(!out.status.passed && !vmu_writes);
    }
}
static void swap_image(void) {
    /* Read back all 128 KiB and browse the resulting real VMD. A second
     * identical medium must not inherit permission to extract its files. */
    const char *path="0:/KUI/backups/vmu/A1-0002/card.vmd";
    setup(2);test_card_image("card-image");kui_media_set(NULL);
    unsigned before=writes;
    struct kui_vmu_view out;
    kui_vmu_image_run(path,0,0,0,&out,log_line,cancelled,progress);
    assert(out.status.passed && out.count==2 && out.copy_ready);
    ++sd.cid;
    kui_vmu_image_run(path,0,0,1,&out,log_line,cancelled,progress);
    assert(!out.status.passed && out.status.errors && writes==before && !vmu_writes);
    kui_vmu_image_run(path,0,0,1,&out,log_line,cancelled,progress);
    assert(!out.status.passed && writes==before && !vmu_writes);
}
static void fill_sd(void) {
    FATFS fs,*mounted;DWORD clusters;FIL file;
    mount_image(&fs);
    assert(f_open(&file,"0:/fill.bin",FA_WRITE|FA_CREATE_NEW)==FR_OK);
    assert(f_getfree("0:",&clusters,&mounted)==FR_OK && clusters && mounted==&fs);
    assert(f_lseek(&file,(FSIZE_t)clusters*fs.csize*512)==FR_OK && f_close(&file)==FR_OK);
    assert(f_getfree("0:",&clusters,&mounted)==FR_OK && !clusters);
    assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
}
static void refuse_delete(const char *mode) {
    if(!strcmp(mode,"delete-full")) fill_sd();
    setup(2);memcpy(original_card,card,sizeof(card));
    struct kui_vmu_view out;
    kui_vmu_app_run(0,0,0,0,&out,log_line,cancelled,progress);assert(out.status.passed);
    kui_vmu_delete_run(0,0,0,false,&out,log_line,cancelled,progress);
    assert(out.delete_ready && !vmu_writes);
    fault=mode;
    kui_vmu_delete_run(0,0,0,true,&out,log_line,cancelled,progress);
    assert((injected || is("delete-full")) && !out.status.passed && !out.delete_ready);
    assert(out.status.errors || out.status.stopped);
    if(is("delete-sample")) assert(!sd.grants && !writes);
    if(is("delete-release")) assert(sd.quarantine && sd.grants);
    assert(!vmu_writes && !memcmp(card,original_card,sizeof(card)));
    /* A retry cannot consume a previously failed confirmation. */
    kui_vmu_delete_run(0,0,0,true,&out,log_line,cancelled,progress);
    assert(!out.status.passed && !vmu_writes);
}
int main(int argc,char **argv) {
    assert(argc==3);
    const char *mode=argv[2];
    if(!strcmp(mode,"seed")) return vmu_fixture_main(argc,argv);
    image=fopen(argv[1],"r+b");assert(image);
    struct stat st;assert(!fstat(fileno(image),&st));image_blocks=(uint64_t)st.st_size/512;
    if(!strcmp(mode,"backup")) backup();
    else if(!strncmp(mode,"restore",7)) cold_restore(mode);
    else if(!strcmp(mode,"image-swap")) swap_image();
    else if(!strcmp(mode,"copy-ok") || !strcmp(mode,"delete-restore") || !strcmp(mode,"delete-remove")) {
        setup(10);test_managed(mode);
    } else if(!strncmp(mode,"delete-",7)) refuse_delete(mode);
    else {
        assert(!strncmp(mode,"bulk-",5));
        test_bulk_copy(mode);
        if(!strcmp(mode,"bulk-ok")) assert(sd.grants==4 && vmu_writes==12);
        else {
            assert(injected && vmu_writes==(strstr(mode,"after-one")?4u:0u));
            if(strstr(mode,"release")) assert(sd.quarantine);
        }
    }
    assert(!connects && !disconnects && !locks && !sd.active && !kui_storage_session_owned());
    assert(sd.passes && sd.streams && sd.releases==sd.passes+sd.streams);
    assert(!fclose(image));return 0;
}
