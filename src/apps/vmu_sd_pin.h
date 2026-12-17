/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_SD_PIN_H
#define KUI_VMU_SD_PIN_H

#include "storage_session.h"
#if KUI_SCI2_STORAGE_GUI
#include "kui/media.h"
#include "kui/vmu_backing.h"
#endif

/* Bind a user's preview or one copy-all transaction to its source card.
 * Each new session validates the current card on its own, but that alone
 * cannot distinguish two healthy, identical copies of a filesystem. */
struct vmu_sd_pin {
    bool sci2;
#if KUI_SCI2_STORAGE_GUI
    struct kui_vmu_sd_identity id;
    struct kui_volume volume;
#endif
};

static inline bool vmu_sd_check(struct vmu_sd_pin *pin,const struct kui_storage_session *session,
                                bool first) {
    if(first) pin->sci2=session->sci2;
    if(pin->sci2!=session->sci2) return false;
    /* Explicit SCIF and IDE volumes have no SCI identity. */
    if(!pin->sci2) return true;
#if KUI_SCI2_STORAGE_GUI
    struct kui_vmu_sd_identity id={0};
    const struct kui_volume *v=kui_media_volume();
    if(!kui_sci2_active() || !kui_storage_session_identity(&id) || !v ||
       !kui_block_range(v->start,v->count,id.sectors)) return false;
    if(first) {
        pin->id=id;
        pin->volume=*v;
        return true;
    }
    return pin->id.sectors==id.sectors && pin->id.high_capacity==id.high_capacity &&
        !memcmp(pin->id.cid,id.cid,sizeof(id.cid)) && pin->volume.start==v->start &&
        pin->volume.count==v->count && pin->volume.partitioned==v->partitioned;
#else
    return false;
#endif
}
#endif
