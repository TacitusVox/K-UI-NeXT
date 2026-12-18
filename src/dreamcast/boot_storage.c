/* SPDX-License-Identifier: GPL-3.0-only */
/* One owner at a time. Image loading runs on the menu thread, diagnostics
 * on its worker. Never reacquire the original SCI driver for comparison. */
#include "boot_storage.h"
#include "platform.h"
#include "sci_audit.h"
#include "sci2_gate.h"
#include "sci2_check.h"
#include "sci2_native.h"
#include "kui/media.h"
#include "kui/vmu_backing.h"
#include <stdio.h>
#include <string.h>

static bool stopped, detected, raw_open, config_read;
static char reason[64];
static struct kui_vmu_sd_identity pinned;
#if !KUI_BOOT_READONLY
static struct kui_volume extent;
#endif

const char *kui_sci2_failure(void) {return reason;}
void kui_sci2_note_failure(const char *s) {
    if(!*reason && s && *s) snprintf(reason,sizeof(reason),"%s",s);
}
void kui_sci2_halt(const char *s) {kui_sci2_note_failure(s);stopped=true;}
void kui_boot_storage_halt(void) {kui_sci2_halt("Storage did not finish safely");}
bool kui_sci2_storage_faulted(void) {return stopped || kui_sci2_quarantined();}
bool kui_sci2_storage_blocked(void) {return kui_sci2_storage_faulted() || kui_sci2_active();}
void kui_sci2_reset_failure(void) {if(!kui_sci2_storage_blocked()) reason[0]=0;}
bool kui_boot_storage_halted(void) {
    if(kui_disc_reset_required() || kui_disc_read_pending(NULL)) kui_sci2_halt("Drive not released");
    return kui_sci2_storage_faulted();
}
/* The native gate owns its own CID. Discovery must not see a ripper
 * lease or switch to another adapter inside a confirmed operation. */
const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {return NULL;}
bool kui_sci_audit_idle(void) {return !kui_sci2_active();}
bool kui_sci_native_try_ide(void) {return false;}
void kui_sci_native_detected(void) {detected=true;}
void kui_sci_native_select(void) { /* boot_sd.c commits the choice after open. */ }
void kui_sci_native_error(const struct kui_storage_errors *e) {
    (void)e;
    if(detected) stopped=true; /* session records the specific transfer error */
}
void kui_boot_config_read(bool reading) {config_read=reading;}
bool kui_boot_reading_config(void) {return config_read;}

static bool match_card(void) {
    struct kui_vmu_sd_identity id;
    if(kui_boot_storage_halted() || !kui_sci2_card_identity(&id) || !id.sectors) return false;
    if(!pinned.sectors) pinned=id;
    return pinned.sectors==id.sectors && pinned.high_capacity==id.high_capacity &&
           !memcmp(pinned.cid,id.cid,sizeof(id.cid));
}

void kui_boot_sci_close(void) {
    if(!kui_sci2_active()) {kui_boot_storage_halt();return;}
    if(raw_open) {
        if(!match_card()) kui_sci2_halt("SCI2 card changed or unreadable");
        if(!kui_sci2_close()) kui_sci2_halt("SCI2 release failed");
        raw_open=false;
    }
#if !KUI_BOOT_READONLY
    else {
        const char *problem=kui_sci2_native_close();
        if(problem) kui_sci2_halt(problem);
    }
#endif
    if(kui_boot_storage_halted()) kui_log("%s. Power off.",reason);
}

bool kui_boot_sci_open(bool raw,struct kui_media_ops *out) {
    if(out) *out=(struct kui_media_ops){0};
    if(kui_boot_storage_halted() || kui_sci2_active() || raw!=!!out) return false;
    kui_sci2_reset_failure();
    detected=false;
    if(raw) {
        if(!kui_sci2_boot_raw(out)) {
            /* Absent adapter is normal in AUTO. Once a card responds a
             * failed ID or release must not lead to a different handoff. */
            if(detected || pinned.sectors || kui_sci2_storage_blocked()) kui_boot_storage_halt();
            return false;
        }
        raw_open=true;
    } else {
#if KUI_BOOT_READONLY
        return false;
#else
        const char *problem=kui_sci2_native_open(!config_read,KUI_VOLUME_BENCHMARK);
        if(problem || !kui_sci2_active()) {
            /* A clean Stop during the comparison releases all ownership.
             * An unconfirmed release always wins over cancellation. */
            if(problem && !strcmp(problem,"Stopped") && !kui_sci2_storage_blocked() &&
               !kui_boot_storage_halted()) return false;
            kui_sci2_halt(problem?problem:"SCI2 missing owner");
            kui_log("SCI2 check failed: %s. Power off.",reason);
            return false;
        }
        /* Pin the mounted extent as well as the physical card across
         * config, measurements, readback and the automatic report. */
        const struct kui_volume *v=kui_media_volume();
        if(!v || !v->count || (extent.count && (v->start!=extent.start ||
           v->count!=extent.count || v->partitioned!=extent.partitioned)))
            kui_sci2_halt("SCI2 volume changed");
        else extent=*v;
        if(!config_read) kui_sci2_guard_vmu_writes(); /* live CID on every write */
#endif
    }
    if(match_card()) return true;
    kui_sci2_halt("SCI2 card changed or unreadable");
    kui_boot_sci_close();
    if(out) *out=(struct kui_media_ops){0};
    return false;
}
