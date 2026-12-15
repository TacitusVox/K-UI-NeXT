/* SPDX-License-Identifier: GPL-3.0-only */
#include "sci2_gate.h"
#include "sci2_session.h"
#include "sci2_trial.h"
#include "platform.h"
#include "sci_sd_bus.h"
#include "kui/vmu_backing.h"
#include <stdio.h>
#include <string.h>

/* One capture worker. Pin the card before the first trial mount, including
 * across the return to original SCI for independent scratch verification. */
static struct kui_vmu_sd_identity expected;
static bool blocked;
static char failure[51];

const char *kui_sci2_failure(void) { return failure; }

void kui_sci2_note_failure(const char *reason) {
    if(reason && *reason && !failure[0])
        snprintf(failure,sizeof(failure),"%s",reason);
}

void kui_sci2_reset_failure(void) {
    /* Save attempts and retries must never erase an unsafe release. */
    if(!kui_sci2_storage_blocked()) failure[0]=0;
}

static void block_storage(const char *reason) {
    kui_sci2_note_failure(reason);
    blocked=true;
}

const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {
    return expected.sectors ? &expected : NULL;
}

bool kui_sci2_storage_blocked(void) {
    if(kui_sci_sd_faulted()) block_storage(kui_sci_sd_release_problem());
    return blocked || kui_sci2_active() || kui_sci2_quarantined();
}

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
static bool restore(void) {
    bool ok=!kui_sci2_storage_blocked() && expected.sectors &&
        kui_sci2_legacy_open(expected.sectors) && kui_sci2_legacy_close();
    if(!ok) block_storage(kui_disc_read_pending(NULL)?"Drive still busy":"SCI restore");
    memset(&expected,0,sizeof(expected));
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
        (void)restore();
        return false;
    }
    return true;
}

bool kui_sci2_capture_open(void) {
    if(!open_session(false,true)) return false;
    kui_log("SCI2 GDI: GD overlap, isolated TX, full readback");
    return true;
}

bool kui_sci2_saved_open(bool writable) {
    if(!open_session(true,writable)) return false;
    kui_log(writable?"SCI2 saved files: streaming reads, isolated TX":"SCI2 Verify: read-only stream");
    return true;
}

bool kui_sci2_capture_close(void) {
    bool unmounted=f_mount(NULL,"0:",0)==FR_OK;
    bool closed=kui_sci2_close();
    if(!unmounted) block_storage("SCI2 unmount");
    if(!closed) kui_sci2_note_failure("SCI2 close");
    bool restored=restore();
    return unmounted && closed && restored;
}
