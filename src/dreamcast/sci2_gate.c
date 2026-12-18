/* SPDX-License-Identifier: GPL-3.0-only */
#include "sci2_gate.h"
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_fault.h"
#endif
#if KUI_SCI2_STORAGE_GUI
#include "sci2_check.h"
#endif
#include "sci2_session.h"
#include "sci2_trial.h"
#include "platform.h"
#include "sci_sd_bus.h"
#include "kui/vmu_backing.h"
#if KUI_SCI2_FTP || KUI_SCI2_STORAGE_GUI
#include "kui/media.h"
#include "diskio.h"
#include <stdlib.h>
#endif
#include <stdio.h>
#include <string.h>

/* One storage worker. Pin the card before the first trial mount, including
 * across the return to original SCI for independent scratch verification. */
static struct kui_vmu_sd_identity expected;
static bool blocked;
static char failure[51];
#if KUI_SCI2_SPECIAL_GUI
static char request[KUI_SCI2_REQUEST_CAP];
const char *kui_sci2_failed_request(void) {return request;}
void kui_sci2_note_request(bool write,uint32_t lba,uint32_t count) {
    if(!failure[0] && !request[0])
        snprintf(request,sizeof(request),"%s LBA %lu  blocks %lu",
            write?"Write":"Read",(unsigned long)lba,(unsigned long)count);
}
#endif

const char *kui_sci2_failure(void) { return failure; }

void kui_sci2_note_failure(const char *reason) {
    if(reason && *reason && !failure[0])
        snprintf(failure,sizeof(failure),"%s",reason);
}

void kui_sci2_reset_failure(void) {
    /* Save attempts and retries must never erase an unsafe release. */
    if(!kui_sci2_storage_blocked()) {
        failure[0]=0;
#if KUI_SCI2_SPECIAL_GUI
        request[0]=0;
#endif
    }
}

static void block_storage(const char *reason) {
    kui_sci2_note_failure(reason);
    blocked=true;
}

#if KUI_SCI2_STORAGE_GUI
void kui_sci2_halt(const char *reason) {block_storage(reason);}
#endif

const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {
    return expected.sectors ? &expected : NULL;
}

bool kui_sci2_storage_faulted(void) {
    if(kui_sci_sd_faulted()) block_storage(kui_sci_sd_release_problem());
    return blocked || kui_sci2_quarantined();
}
bool kui_sci2_storage_blocked(void) {
    return kui_sci2_storage_faulted() || kui_sci2_active();
}

#if !KUI_SCI2_SPECIAL_GUI
bool kui_sci2_legacy_close(void) {
    kui_sd_disconnect();
    if(kui_sci_sd_faulted()) {
        block_storage(kui_sci_sd_release_problem());
        kui_log("SCI release failed (%s). Power cycle required.",failure);
    }
    return !kui_sci2_storage_blocked();
}

static bool pin_or_match(uint64_t blocks) {
    struct kui_vmu_sd_identity actual;
    bool valid=kui_storage_active()==KUI_STORAGE_SCI && kui_sd_card_identity(&actual) && actual.sectors;
    if(valid) {
        if(!blocks && !expected.sectors) {
            expected=actual;
            return true;
        }
        if(blocks && blocks==expected.sectors && actual.sectors==blocks &&
           actual.high_capacity==expected.high_capacity &&
           !memcmp(actual.cid,expected.cid,sizeof(actual.cid))) return true;
    }
    block_storage(valid?"SCI card changed":"SCI card ID unreadable");
    kui_log("%s. Power cycle required.",failure);
    kui_sci2_legacy_close();
    return false;
}

bool kui_sci2_legacy_open(uint64_t blocks) {
    if(kui_sci2_storage_blocked() || kui_disc_read_pending(NULL)) return false;
    /* No auto-discovery during a lease transition. */
    kui_sd_set_params(KUI_STORAGE_SCI,true);
    if(!kui_sd_connect()) {
        kui_sci2_note_failure(kui_sci_sd_release_problem());
        block_storage(blocks?"SCI reconnect":"SCI initial connection");
        return false;
    }
    return pin_or_match(blocks);
}

/* Return to the same device before the caller can save any diagnostics.
 * A failed or uncertain DMA release forbids even a log write. */
static bool restore(bool keep_connected) {
    bool ok=!kui_sci2_storage_blocked() && expected.sectors &&
        kui_sci2_legacy_open(expected.sectors) && (keep_connected || kui_sci2_legacy_close());
    if(!ok) block_storage(kui_disc_read_pending(NULL)?"Drive still busy":"SCI restore");
#if KUI_SCI2_STORAGE_GUI
    kui_log("SCI2 handback: legacy SCI ID %s",ok?"verified":"failed or blocked");
#endif
    if(!keep_connected || !ok) memset(&expected,0,sizeof(expected));
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    return ok;
}

static bool open_session(bool connected,bool writable) {
    if(expected.sectors || kui_sci2_storage_blocked() ||
       kui_storage_selected()!=KUI_STORAGE_SCI || kui_disc_read_pending(NULL)) {
        if(connected) (void)kui_sci2_legacy_close();
        return false;
    }
    kui_log(writable?"SCI2 test: compare reads, write scratch, verify via original SCI":
                     "SCI2 Verify: read comparison only, no scratch writes");
    /* A saved job was selected on the live legacy mount. Read its CID
     * before disconnecting so a different device cannot take its place. */
    bool pinned=connected?pin_or_match(0):kui_sci2_legacy_open(0);
    if(!pinned || !kui_sci2_legacy_close() ||
       !kui_sci2_trial(expected.sectors,writable) || kui_cancelled() ||
       !kui_sci2_open(writable,true,expected.sectors)) {
        if(!kui_cancelled()) kui_sci2_note_failure("SCI2 preflight");
        (void)restore(false);
        return false;
    }
    return true;
}

bool kui_sci2_capture_open(void) {
    if(!open_session(false,true)) return false;
    kui_log("SCI2 capture: isolated TX");
    return true;
}

bool kui_sci2_saved_open(bool writable) {
    if(!open_session(true,writable)) return false;
    kui_log(writable?"SCI2 saved files: streaming reads, isolated TX":"SCI2 Verify: read-only stream");
    return true;
}

#if KUI_SCI2_FTP || KUI_SCI2_STORAGE_GUI
/* FTP must be able to open a full volume, including a data-only card.
 * Compare the volume header and adjacent sectors on the two drivers
 * without creating a file or depending on a particular GUI installation.
 * The server cannot mount, load its password or publish until this passes. */
static bool volume_open(bool writable,enum kui_sci2_volume_mode mode) {
    const bool network=mode==KUI_VOLUME_FTP;
    /* A stopped job still publishes its findings after handback. Keep
     * the Stop latch and all card and transfer checks intact. */
    const bool result=mode==KUI_VOLUME_TEST_RESULT;
    /* File Manager also requests a final protected relist with Stop
     * already held. A new Stop during a normal preflight still aborts. */
    const bool finishing=mode==KUI_VOLUME_SCAN_REPORT || result || (!writable && kui_cancelled());
    /* Writable jobs and FTP compare a full 32 KiB. Ordinary browsing
     * compares 4 KiB and gets a write-protected device, including remounts. */
    const unsigned sectors=writable?64:8, bytes=sectors*512;
    const char *name=network?"FTP":"Local";
    if((expected.sectors!=0)!=result || kui_sci2_storage_blocked() ||
       kui_storage_selected()!=KUI_STORAGE_SCI || kui_disc_read_pending(NULL)) {
        (void)kui_sci2_legacy_close();
        return false;
    }
#if KUI_SCI2_STORAGE_GUI
    kui_log("%s: legacy SCI checks ID and %u sectors before SCI2",name,sectors);
#endif
    if(!pin_or_match(result?expected.sectors:0)) return false;
    uint8_t *sample=aligned_alloc(32,2*bytes);
    bool ready=sample && (finishing || !kui_cancelled()) && !disk_initialize(0) &&
        disk_read(0,sample,0,sectors)==RES_OK;
    struct kui_volume before=*kui_media_volume();
    bool released=kui_sci2_legacy_close();
    bool opened=false;
    if(ready && released && (finishing || !kui_cancelled())) {
#if KUI_SCI2_STORAGE_GUI
        if(mode==KUI_VOLUME_MEDIA || mode==KUI_VOLUME_SCAN_REPORT)
            opened=kui_sci2_media_session(writable,expected.sectors);
        else
#endif
#if KUI_SCI2_FTP
        if(network) opened=kui_sci2_ftp_session(expected.sectors);
        else
#endif
            opened=kui_sci2_open(writable,true,expected.sectors);
    }
    if(opened && disk_initialize(0)==(writable?0:STA_PROTECT)) {
        const struct kui_volume *after=kui_media_volume();
        if(after->start==before.start && after->count==before.count &&
           after->partitioned==before.partitioned &&
           disk_read(0,sample+bytes,0,sectors)==RES_OK &&
           !memcmp(sample,sample+bytes,bytes) && (finishing || !kui_cancelled())) {
            free(sample);
            kui_log("%s SCI2: CID and volume matched, streaming RX, %s",name,writable?"isolated TX":"read-only");
            return true;
        }
    }
    if(finishing || !kui_cancelled()) kui_sci2_note_failure(network?(sample?"FTP volume check":"FTP check memory"):
                                               (sample?"SCI2 volume check":"SCI2 check memory"));
    free(sample);
    if(opened && !kui_sci2_close()) kui_sci2_note_failure(network?"FTP device close":"SCI2 device close");
    (void)restore(false);
    return false;
}
#endif

#if KUI_SCI2_FTP
bool kui_sci2_ftp_open(void) { return volume_open(true,KUI_VOLUME_FTP); }
#endif

static bool close_session(bool keep_connected) {
    bool unmounted=f_mount(NULL,"0:",0)==FR_OK;
    bool closed=kui_sci2_close();
    if(!unmounted) block_storage("SCI2 unmount");
    if(!closed) kui_sci2_note_failure("SCI2 close");
    bool restored=restore(keep_connected && unmounted && closed);
    return unmounted && closed && restored;
}

bool kui_sci2_capture_close(void) { return close_session(false); }

#if KUI_SCI2_STORAGE_GUI
bool kui_sci2_local_open(bool writable,enum kui_sci2_volume_mode mode) {
    return volume_open(writable,mode);
}
bool kui_sci2_local_finish(void) {
    /* Keep the pin through the transition. The second check must reject
     * even a same-size card swapped after the first successful handback. */
    if(!close_session(true)) return false;
    if(volume_open(true,KUI_VOLUME_TEST_RESULT)) return true;
    memset(&expected,0,sizeof(expected));
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    return false;
}
#endif
#endif
