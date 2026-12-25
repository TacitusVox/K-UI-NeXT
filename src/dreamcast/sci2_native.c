/* SPDX-License-Identifier: GPL-3.0-only */
/* GUI-only shared filesystem sessions. One worker owns the card across
 * checked phase changes, even when the controller must be reopened. */
#include "platform.h"
#include "sci2_native.h"
#include "sci2_bounds.h"
#include "sci2_gate.h"
#include "sci_audit.h"
#include "kui/cd_audio.h"
#include "kui/media.h"
#include "kui/vmu_backing.h"
#include "diskio.h"
#include <stdlib.h>
#include <string.h>

struct card_view {
    struct kui_vmu_sd_identity id;
    struct kui_volume volume;
#if KUI_SCI2_SPECIAL_GUI
    uint32_t crc;
    enum kui_sci2_volume_mode mode;
    bool writable;
#endif
};
static struct card_view current; /* Sole worker, cleared on every close. */

static bool drive_busy(void) {
#if KUI_SCI2_BOOT
    return kui_disc_reset_required() || kui_disc_read_pending(NULL);
#else
    return kui_cd_audio_owns_drive() || kui_disc_reset_required() || kui_disc_read_pending(NULL);
#endif
}
static bool same_id(const struct kui_vmu_sd_identity *a,const struct kui_vmu_sd_identity *b) {
    return a->sectors && a->sectors==b->sectors && a->high_capacity==b->high_capacity &&
        !memcmp(a->cid,b->cid,sizeof(a->cid));
}
static bool same_extent(const struct kui_volume *a,const struct kui_volume *b) {
    return a->start==b->start && a->count==b->count && a->partitioned==b->partitioned;
}
static bool live(const struct card_view *view) {
    struct kui_vmu_sd_identity id;
    return !drive_busy() && kui_sci2_card_identity(&id) && same_id(&id,&view->id);
}
static const char *halt(const char *reason) {
    kui_sci2_halt(reason);
    return reason;
}

/* A failed f_mount can still have registered the stack object. Detach
 * before it expires, including when the BPB is corrupt or Stop arrives. */
static const char *bounded_sample(struct card_view *view,uint8_t *sample,unsigned sectors) {
    if(!view->id.sectors || view->id.sectors>UINT32_MAX || disk_initialize(0)!=STA_PROTECT)
        return "SCI2 protected volume unavailable";
    view->volume=*kui_media_volume();
    if(view->volume.count<sectors ||
       !kui_block_range(view->volume.start,view->volume.count,view->id.sectors))
        return "SCI2 volume out of bounds";
    FATFS fs;
    bool ok=f_mount(&fs,"0:",1)==FR_OK && (fs.fs_type==FS_FAT32 || fs.fs_type==FS_EXFAT) &&
        disk_initialize(0)==STA_PROTECT && disk_read(0,sample,0,sectors)==RES_OK &&
        kui_sci2_fits_volume(&fs,sample,view->volume.count);
    if(f_mount(NULL,"0:",0)!=FR_OK) return halt("SCI2 discovery unmount failed");
    return ok?NULL:"SCI2 filesystem check failed";
}

static const char *close_device(const struct card_view *view,const char *problem) {
    /* Check the live card even after Stop. The driver's final sync checks
     * the CID again before giving up ownership of a writable card. */
    if(!kui_sci2_storage_faulted() && !live(view))
        problem=halt("SCI2 card identity unavailable or changed");
    bool released=kui_sci2_close();
    if(!released || kui_sci2_storage_faulted()) return halt("SCI2 release failed");
    return problem;
}

static const char *qualify(bool writable,enum kui_sci2_volume_mode mode,const struct card_view *prior) {
    /* Eight sectors fit a single full-width burst. Use the guarded
     * two-sector stream for read-only sessions so the comparison also
     * exercises streaming on cards that support continuous reads. */
    const bool media=(!writable && mode!=KUI_VOLUME_CAPTURE) || mode==KUI_VOLUME_MEDIA || mode==KUI_VOLUME_SCAN_REPORT;
    /* A final report, history or read-only relist may intentionally follow Stop. */
    const bool finishing=mode==KUI_VOLUME_TEST_RESULT || mode==KUI_VOLUME_SCAN_REPORT ||
        (!prior && mode!=KUI_VOLUME_CHECK && !writable && kui_cancelled());
    if(!finishing && kui_cancelled()) return "Stopped";
    if(kui_sci2_storage_blocked() || kui_sci2_expected_card() || current.id.sectors ||
       !kui_sci_audit_idle()) return "SCI2 already in use";
    if(drive_busy()) return "Drive busy. Stop disc activity first.";
    const unsigned sectors=writable || mode==KUI_VOLUME_CAPTURE || mode==KUI_VOLUME_BOUNDED ||
        mode==KUI_VOLUME_CHECK?64u:8u;
    const size_t bytes=sectors*512u;
    uint8_t *sample=aligned_alloc(32,2u*bytes);
    if(!sample) return "Insufficient memory for SCI2 check";
    struct card_view view={0};
#if KUI_SCI2_SPECIAL_GUI
    view.mode=mode;
    view.writable=writable;
#endif
    const char *problem=NULL;
    if(!kui_sci2_discover(&view.id)) {
        free(sample);
        if(prior) return halt("SCI2 session card unavailable");
        /* AUTO without a boot marker may continue to IDE only when no
         * SCI card answered. Never replay an operation on another card. */
        if(!kui_sci2_storage_blocked() && !drive_busy() && !kui_cancelled() && kui_sci_native_try_ide()) {
            kui_sci2_reset_failure();
            return NULL;
        }
        return "SCI2 discovery failed";
    }
    if(!finishing && kui_cancelled()) problem="Stopped";
    else problem=bounded_sample(&view,sample,sectors);
    if(!problem && prior && (!same_id(&prior->id,&view.id) || !same_extent(&prior->volume,&view.volume)))
        problem=halt("SCI2 session card changed");
#if KUI_SCI2_SPECIAL_GUI
    /* Use bounded I/O for the independent capture sample and readback.
     * This phase must never install streaming or transmit callbacks. */
    if(!problem && mode==KUI_VOLUME_BOUNDED) {
        if(!prior || writable || !live(&view)) problem=halt("SCI2 bounded identity changed");
        else if(kui_cancelled()) problem="Stopped";
        else {
            current=view;
            kui_sci_native_select();
            goto done;
        }
    }
#endif
    problem=close_device(&view,problem);
    if(problem) goto done;
    if(!finishing && kui_cancelled()) {problem="Stopped";goto done;}
    if(drive_busy() || !kui_sci_audit_idle()) {problem="Storage busy before SCI2 reopen";goto done;}
    /* The old FatFs registration and disk cache are gone. A second SD
     * initialization, live CID and streaming read must agree, byte for byte.
     * Both views lack TX and sync callbacks throughout the comparison. */
    if(!kui_sci2_native_stream(&view.id,media)) {
        problem=halt("SCI2 could not reopen the same card");goto done;
    }
    if(disk_initialize(0)!=STA_PROTECT || !same_extent(kui_media_volume(),&view.volume) ||
       disk_read(0,sample+bytes,0,sectors)!=RES_OK || memcmp(sample,sample+bytes,bytes) || !live(&view))
        problem=halt("SCI2 card or volume comparison failed");
    else if(!finishing && kui_cancelled()) problem="Stopped";
    else if(writable && (!kui_sci2_native_enable_write() || disk_initialize(0)!=0 ||
                        !same_extent(kui_media_volume(),&view.volume) || !live(&view)))
        problem=halt("SCI2 writable volume changed");
    if(!problem && !finishing && kui_cancelled()) problem="Stopped";
    if(problem) problem=close_device(&view,problem);
    else {
#if KUI_SCI2_SPECIAL_GUI
        if(mode==KUI_VOLUME_CHECK) view.crc=kui_crc32(0,sample,bytes);
#endif
        current=view;
        kui_sci_native_select();
        kui_log("SCI2: %u sectors matched, %s",sectors,writable?"verified writer":"read only");
    }
done:
    free(sample);
    return problem;
}

const char *kui_sci2_native_open(bool writable,enum kui_sci2_volume_mode mode) {
    return qualify(writable,mode,NULL);
}
const char *kui_sci2_native_close(void) {
    if(!current.id.sectors) return halt("SCI2 lost session owner");
    const char *problem=f_mount(NULL,"0:",0)==FR_OK?NULL:halt("SCI2 unmount failed");
    problem=close_device(&current,problem);
    memset(&current,0,sizeof(current));
    return problem;
}
const char *kui_sci2_native_finish_test(void) {
    struct card_view prior=current;
    const char *problem=kui_sci2_native_close();
    return problem?problem:qualify(true,KUI_VOLUME_TEST_RESULT,&prior);
}

#if KUI_SCI2_SPECIAL_GUI
uint32_t kui_sci2_native_crc(void) { return current.crc; }

const char *kui_sci2_native_reopen(bool writable,enum kui_sci2_volume_mode mode) {
    struct card_view prior=current;
    const char *problem=kui_sci2_native_close();
    return problem?problem:qualify(writable,mode,&prior);
}

const char *kui_sci2_native_retry_read(uint64_t before) {
    /* A failed disk read itself advances the epoch once. Any additional
     * mutation, including a failed write, disqualifies this lookup. */
    struct card_view prior=current;
    if(!prior.id.sectors || !prior.writable || prior.mode!=KUI_VOLUME_MEDIA ||
       kui_storage_selected()!=KUI_STORAGE_SCI || drive_busy() || kui_cancelled() ||
       kui_sci2_storage_faulted() || strcmp(kui_sci2_failure(),"SCI2 read / timeout") ||
       kui_media_mutation_epoch()!=before+1u) {
        const char *problem=kui_sci2_native_close();
        return problem?problem:"SCI2 read retry refused";
    }
    if(f_mount(NULL,"0:",0)!=FR_OK) kui_sci2_halt("SCI2 retry unmount failed");
    bool retired=kui_sci2_retire_read();
    memset(&current,0,sizeof(current));
    if(!retired) return halt("SCI2 read release failed");
    kui_sci2_reset_failure();
    return qualify(true,KUI_VOLUME_MEDIA,&prior);
}
#endif
