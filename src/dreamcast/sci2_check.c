/* SPDX-License-Identifier: GPL-3.0-only */
#include "sci2_check.h"
#include "sci2_bounds.h"
#include "platform.h"
#include "sci2_gate.h"
#include "sci_audit.h"
#include "storage_session.h"
#include "kui/cd_audio.h"
#include "kui/media.h"
#include "kui/vmu_backing.h"
#include "diskio.h"
#include <stdlib.h>
#include <string.h>

static bool drive_busy(void) {
    return kui_cd_audio_owns_drive() || kui_disc_reset_required() || kui_disc_read_pending(NULL);
}
static void halt(struct kui_sci2_check *r,const char *reason) {
    kui_sci2_halt(reason);
    r->halted=true;
    r->message=reason;
}
static bool stopped(struct kui_sci2_check *r) {
    if(!kui_cancelled()) return false;
    r->stopped=true;
    r->message="Card check stopped";
    return true;
}

#if KUI_SCI2_SPECIAL_GUI
/* The session compares protected discovery and a fresh SCI2 stream. Its
 * second view stays read-only while we collect the result for the UI. */
static bool check_native(struct kui_sci2_check *r) {
    struct kui_storage_session card={0};
    const char *problem=kui_storage_session_check(&card,&r->crc);
    if(problem) {
        if(kui_sci2_storage_faulted()) halt(r,*kui_sci2_failure()?kui_sci2_failure():problem);
        else if(kui_storage_session_stopped(problem)) {
            r->stopped=true;r->message="Card check stopped";
        } else r->message=problem;
        return false;
    }
    FATFS fs;
    struct kui_vmu_sd_identity id={0};
    bool ok=false;
    r->message="SCI2 volume check failed";
    if(stopped(r)) goto done;
    if(!card.sci2 || !kui_sci2_active() || drive_busy() || !kui_sci_audit_idle() ||
       kui_storage_selected()!=KUI_STORAGE_SCI || disk_initialize(0)!=STA_PROTECT) {
        halt(r,"SCI2 protected session changed");goto done;
    }
    if(f_mount(&fs,"0:",1)!=FR_OK || (fs.fs_type!=FS_FAT32 && fs.fs_type!=FS_EXFAT) ||
       disk_initialize(0)!=STA_PROTECT) goto done;
    const struct kui_volume v=*kui_media_volume();
    if(!kui_sci2_card_identity(&id) || !id.sectors || id.sectors>UINT32_MAX ||
       v.count<KUI_SCI2_CHECK_SECTORS || !kui_block_range(v.start,v.count,id.sectors)) {
        halt(r,"SCI2 card or volume changed");goto done;
    }
    r->exfat=fs.fs_type==FS_EXFAT;
    r->sectors=(uint32_t)id.sectors;r->start=v.start;r->count=v.count;r->partitioned=v.partitioned;
    ok=true;
done:
    /* Even a failed mount registered fs. Close it before the stack frame
     * expires, and never let Stop hide a failed CID check or release. */
    problem=kui_storage_session_close(&card);
    if(problem || kui_sci2_storage_faulted() || kui_sci2_active()) {
        halt(r,*kui_sci2_failure()?kui_sci2_failure():problem?problem:"SCI2 release failed");
        r->stopped=false;
    } else if(!r->halted && !stopped(r) && ok) {
        r->passed=true;r->message="PASS  SCI2 reads match";
    }
    return r->passed;
}
#else
#define SAMPLE_BYTES (512u*KUI_SCI2_CHECK_SECTORS)

static bool same_id(const struct kui_vmu_sd_identity *a,const struct kui_vmu_sd_identity *b) {
    return a->sectors==b->sectors && a->high_capacity==b->high_capacity &&
           !memcmp(a->cid,b->cid,sizeof(a->cid));
}
/* Discover before touching original SCI. No expected card, boot volume
 * or filesystem cache is borrowed. A new read-only FatFs registration
 * verifies that the selected extent contains a usable filesystem. */
static bool sample_sci2(struct kui_sci2_check *r,struct kui_vmu_sd_identity *id,uint8_t *data) {
    if(!kui_sci2_discover(id)) {
        r->message="SCI2 discovery failed";
        if(kui_sci2_storage_faulted()) halt(r,"SCI2 discovery release failed");
        return false;
    }
    bool registered=false,ok=false;
    FATFS fs;
    struct kui_vmu_sd_identity fresh;
    r->message="SCI2 volume check failed";
    if(stopped(r)) goto done;
    if(!id->sectors || id->sectors>UINT32_MAX || disk_initialize(0)!=STA_PROTECT) goto done;
    const struct kui_volume v=*kui_media_volume();
    if(v.count<KUI_SCI2_CHECK_SECTORS || !kui_block_range(v.start,v.count,id->sectors)) goto done;
    registered=true; /* f_mount registers even when its first read fails. */
    if(f_mount(&fs,"0:",1)!=FR_OK || (fs.fs_type!=FS_FAT32 && fs.fs_type!=FS_EXFAT) ||
       disk_initialize(0)!=STA_PROTECT) goto done;
    if(stopped(r)) goto done;
    r->exfat=fs.fs_type==FS_EXFAT;
    r->sectors=(uint32_t)id->sectors;r->start=v.start;r->count=v.count;r->partitioned=v.partitioned;
    r->message="SCI2 sector read failed";
    if(disk_read(0,data,0,KUI_SCI2_CHECK_SECTORS)!=RES_OK) goto done;
    if(!kui_sci2_fits_volume(&fs,data,r->count)) {
        r->message="Filesystem exceeds volume bounds";
        goto done;
    }
    r->crc=kui_crc32(0,data,SAMPLE_BYTES);
    ok=true;
done:
    if(registered && f_mount(NULL,"0:",0)!=FR_OK) {
        halt(r,"SCI2 unmount failed");ok=false;
    }
    if(ok && (!kui_sci2_card_identity(&fresh) || !same_id(id,&fresh))) {
        halt(r,"SCI2 card ID changed");ok=false;
    }
    if(!kui_sci2_close() || kui_sci2_storage_faulted()) {
        if(!r->halted) halt(r,kui_sci2_storage_faulted() || ok || r->stopped ?
                            "SCI2 release failed":r->message);
        ok=false;
    }
    return ok;
}

/* Explicit SCI only. No AUTO probe, FatFs mount, writes or retained pin.
 * disk_initialize rediscovers the partition after the media owner changed. */
static bool compare_sci(struct kui_sci2_check *r,const struct kui_vmu_sd_identity *id,uint8_t *data) {
    bool ok=false;
    struct kui_vmu_sd_identity ref;
    kui_sd_set_params(KUI_STORAGE_SCI,true);
    if(!kui_sd_connect()) {
        halt(r,"SCI reference unavailable");
        goto done;
    }
    if(kui_storage_active()!=KUI_STORAGE_SCI || !kui_sd_card_identity(&ref) || !same_id(id,&ref)) {
        halt(r,"Card ID or capacity differs");goto done;
    }
    if(stopped(r)) goto done;
    if(disk_initialize(0)!=0) {halt(r,"SCI reference volume failed");goto done;}
    const struct kui_volume *v=kui_media_volume();
    if(v->start!=r->start || v->count!=r->count || v->partitioned!=r->partitioned) {
        halt(r,"Volume boundaries differ");goto done;
    }
    if(disk_read(0,data+SAMPLE_BYTES,0,KUI_SCI2_CHECK_SECTORS)!=RES_OK) {
        halt(r,"SCI reference read failed");goto done;
    }
    if(!kui_sd_card_identity(&ref) || !same_id(id,&ref)) {
        halt(r,"Card changed during comparison");goto done;
    }
    if(memcmp(data,data+SAMPLE_BYTES,SAMPLE_BYTES)) {
        halt(r,"Volume contents differ");goto done;
    }
    ok=true;
done:
    if(!kui_sci2_legacy_close()) {
        if(!r->halted) halt(r,"SCI release failed");
        ok=false;
    }
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    return ok;
}
#endif

bool kui_sci2_check_card(struct kui_sci2_check *out) {
    if(!out) return false;
    *out=(struct kui_sci2_check){.message="SCI storage required"};
    if(kui_sci2_storage_faulted()) {halt(out,"Storage already halted");return false;}
    if(kui_storage_selected()!=KUI_STORAGE_SCI) return false;
    if(kui_storage_session_owned() || kui_sci2_active() || kui_sci2_expected_card() ||
       !kui_sci_audit_idle() || drive_busy()) {
        out->message="Card or drive busy. Stop other work first.";return false;
    }
    if(stopped(out)) return false;
#if KUI_SCI2_SPECIAL_GUI
    return check_native(out);
#else
    uint8_t *data=aligned_alloc(32,2u*SAMPLE_BYTES);
    if(!data) {out->message="Insufficient RAM for card check";return false;}
    struct kui_vmu_sd_identity id={0};
    kui_sci2_reset_failure();
    kui_log("Card check: independent SCI2 discovery, read-only");
    if(sample_sci2(out,&id,data) && !stopped(out)) {
        if(drive_busy() || !kui_sci_audit_idle() || kui_sci2_active() ||
           kui_storage_selected()!=KUI_STORAGE_SCI) {
            out->message="Storage busy before SCI reference";
        } else {
            kui_log("Card check: independent SCI reference, reads only");
            if(compare_sci(out,&id,data) && !stopped(out)) {
                out->passed=true;out->message="PASS  SCI2 and SCI match";
            }
        }
    }
    free(data);
    if(out->halted) out->stopped=false;
    return out->passed;
#endif
}
