/* SPDX-License-Identifier: GPL-3.0-only */
/* Real gate, simulated device leases. A failed release stays latched until
 * reset, so run each scenario in a fresh process. */
#include "sci2_gate.h"
#include "sci2_session.h"
#include "sci2_trial.h"
#include "platform.h"
#include "sci_sd_bus.h"
#include "kui/vmu_backing.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum fault {
    NORMAL, NO_DEVICE, WRONG_DEVICE, NO_ID, EMPTY_ID, RELEASE,
    TRIAL_SWAP, TRIAL_FAILED, TRIAL_POISON, STOP, OPEN_FAILED, OPEN_POISON,
    UNMOUNT, CLOSE_FAILED, CLOSE_POISON, PENDING,
    RESTORE_CONNECT, RESTORE_ID, RESTORE_CID, RESTORE_SIZE, RESTORE_TYPE, RESTORE_RELEASE
};
enum lease { PIN, TRIAL, RESTORE };
enum operation { NEW_CAPTURE, SAVED_VERIFY, SAVED_RESUME };
static const struct kui_vmu_sd_identity card={
    .cid={42,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}, .sectors=250000000, .high_capacity=true
};
static struct {
    enum fault fault;
    enum lease lease;
    enum operation operation;
    unsigned selected,requested,attempts,identities,disconnects,trials,opens,unmounts,closes;
    bool pending,cancel,legacy,active,poison,faulted;
} s={.selected=KUI_STORAGE_SCI,.requested=KUI_STORAGE_AUTO};

void kui_log(const char *fmt,...) {(void)fmt;}
bool kui_cancelled(void) {return s.cancel;}
bool kui_disc_read_pending(void *ctx) {assert(!ctx);return s.pending;}
bool kui_sci2_active(void) {return s.active;}
bool kui_sci2_quarantined(void) {return s.poison;}
const char *kui_sci_sd_release_problem(void) {return s.faulted?"SCI restore GPIO":NULL;}
bool kui_sci_sd_faulted(void) {return s.faulted;}
unsigned kui_storage_selected(void) {return s.selected;}
unsigned kui_storage_active(void) {return s.fault==WRONG_DEVICE?KUI_STORAGE_SCIF:s.selected;}

static void pinned(void) {
    const struct kui_vmu_sd_identity *id=kui_sci2_expected_card();
    assert(id && id->sectors==card.sectors && id->high_capacity==card.high_capacity);
    assert(!memcmp(id->cid,card.cid,sizeof(card.cid)));
}
void kui_sd_set_params(unsigned transport,bool crc) {
    assert(crc && !s.legacy && !s.active);
    assert(transport==KUI_STORAGE_SCI || transport==KUI_STORAGE_AUTO);
    s.requested=transport;
}
bool kui_sd_connect(void) {
    assert(!s.legacy && !s.pending && !kui_sci2_storage_blocked());
    assert(s.requested==KUI_STORAGE_SCI && s.attempts==s.disconnects);
    if(s.lease==PIN) assert(s.operation==NEW_CAPTURE && !kui_sci2_expected_card());
    else pinned();
    ++s.attempts;
    if(s.fault==NO_DEVICE || (s.lease==RESTORE && s.fault==RESTORE_CONNECT)) return false;
    s.legacy=true;
    return true;
}
bool kui_sd_card_identity(struct kui_vmu_sd_identity *out) {
    assert(s.legacy && kui_storage_active()==KUI_STORAGE_SCI);
    ++s.identities;
    *out=card;
    if(s.fault==NO_ID || (s.lease==RESTORE && s.fault==RESTORE_ID)) return false;
    if(s.fault==EMPTY_ID) out->sectors=0;
    if(s.lease==TRIAL && s.fault==TRIAL_SWAP) out->cid[0]^=1;
    if(s.lease==RESTORE) {
        if(s.fault==RESTORE_CID) out->cid[15]^=1;
        if(s.fault==RESTORE_SIZE) --out->sectors;
        if(s.fault==RESTORE_TYPE) out->high_capacity=false;
    }
    return true;
}
void kui_sd_disconnect(void) {
    assert(s.legacy && !s.active);
    ++s.disconnects;
    s.legacy=false;
    if(s.fault==RELEASE || (s.lease==RESTORE && s.fault==RESTORE_RELEASE)) s.faulted=true;
}

bool kui_sci2_trial(uint64_t blocks,bool writable) {
    assert(blocks==card.sectors && !s.legacy && !s.active && !s.faulted);
    assert(writable==(s.operation!=SAVED_VERIFY));
    assert(s.identities==1 && s.disconnects==1 && !s.trials);
    pinned();
    ++s.trials;
    /* The original card is already pinned, even between leases. */
    assert(!kui_sci2_capture_open());
    s.lease=TRIAL;
    if(!kui_sci2_legacy_open(blocks)) return false;
    assert(kui_sci2_legacy_close());
    s.lease=RESTORE;
    s.cancel=s.fault==STOP; /* User presses Stop after the last successful pass. */
    s.poison=s.fault==TRIAL_POISON;
    return s.fault!=TRIAL_FAILED && !s.poison;
}
bool kui_sci2_open(bool writable,bool stream,uint64_t blocks) {
    assert(writable==(s.operation!=SAVED_VERIFY));
    assert(stream && blocks==card.sectors && !s.cancel && !s.legacy);
    assert(s.trials==1 && s.disconnects==2 && !s.opens && !s.poison);
    pinned();
    ++s.opens;
    s.poison=s.fault==OPEN_POISON;
    s.active=s.fault!=OPEN_FAILED && !s.poison;
    return s.active;
}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {
    assert(!fs && !strcmp(path,"0:") && !opt && s.active && !s.unmounts);
    ++s.unmounts;
    return s.fault==UNMOUNT?FR_DISK_ERR:FR_OK;
}
bool kui_sci2_close(void) {
    assert(s.active && s.unmounts==1 && !s.closes);
    ++s.closes;
    s.active=false;
    s.pending=s.fault==PENDING;
    s.poison=s.fault==CLOSE_POISON;
    return s.fault!=CLOSE_FAILED && !s.poison;
}

static void admission(void) {
    s.selected=KUI_STORAGE_SCIF;
    assert(!kui_sci2_capture_open());
    s.selected=KUI_STORAGE_IDE;
    assert(!kui_sci2_capture_open());
    s.selected=KUI_STORAGE_SCI;
    s.pending=true;
    assert(!kui_sci2_capture_open() && !kui_sci2_legacy_open(0));
    s.pending=false;
    s.poison=true;
    assert(kui_sci2_storage_blocked() && !kui_sci2_capture_open());
    s.poison=false;
    assert(!s.attempts && !s.trials && !s.opens);
}

/* Even an early refusal must release the incoming legacy lease. A fresh
 * discovery or a second disconnect would invalidate the caller's cleanup. */
static void saved_refused(void) {
    unsigned before=s.disconnects;
    s.legacy=true;
    assert(!kui_sci2_saved_open(false));
    assert(!s.legacy && s.disconnects==before+1);
    assert(!s.attempts && !s.identities && !s.trials && !s.opens);
    assert(!kui_sci2_expected_card());
}

static void run(enum operation operation,enum fault f) {
    s.fault=f;
    s.operation=operation;
    bool opened;
    if(operation==NEW_CAPTURE) opened=kui_sci2_capture_open();
    else {
        /* The unmounted original card supplied the selected checkpoint.
         * Consume this lease even on failure. Never reconnect to pin it. */
        s.legacy=true;
        s.attempts=1;
        opened=kui_sci2_saved_open(operation==SAVED_RESUME);
    }
    assert(opened==(f==NORMAL || f>=UNMOUNT));
    assert(s.trials==(f==NORMAL || f>=TRIAL_SWAP));
    assert(s.opens==(f==NORMAL || f>=OPEN_FAILED));
    if(opened) {
        assert(s.active && kui_sci2_storage_blocked());
        assert(!kui_sci2_capture_open() && !kui_sci2_legacy_open(card.sectors));
        assert(kui_sci2_capture_close()==(f==NORMAL));
    }
    assert(s.closes==opened && !s.legacy && !s.active);
    assert(!kui_sci2_expected_card() && s.requested==KUI_STORAGE_AUTO);
    assert(s.attempts==s.disconnects+(f==NO_DEVICE || f==RESTORE_CONNECT));
    /* sd.c checks this latch before all ordinary connections, including
     * the one used to save diagnostics. Only a verified restore allows it. */
    bool safe=f==NORMAL || f==STOP || f==TRIAL_FAILED || f==OPEN_FAILED || f==CLOSE_FAILED;
    assert(kui_sci2_storage_blocked()==!safe);
    if(f==NORMAL || f==STOP) assert(!*kui_sci2_failure());
    if(f==RELEASE || f==RESTORE_RELEASE) assert(!strcmp(kui_sci2_failure(),"SCI restore GPIO"));
    if(f==NO_ID || f==EMPTY_ID) assert(!strcmp(kui_sci2_failure(),"SCI card ID unreadable"));
    if(f==RESTORE_CID || f==RESTORE_SIZE) assert(!strcmp(kui_sci2_failure(),"SCI card changed"));
    if(!safe) assert(*kui_sci2_failure());
    if(safe) assert(s.identities==3 && s.disconnects==3);
    if(s.poison || f==UNMOUNT || f==PENDING) assert(s.attempts==2);
    if(!safe) {
        unsigned attempts=s.attempts;
        s.pending=false;
        assert(!kui_sci2_capture_open() && !kui_sci2_legacy_open(0));
        assert(s.attempts==attempts);
    }
}
int main(void) {
    admission();
    char reason[]="DMA short";
    kui_sci2_note_failure(reason);
    reason[0]=0;
    kui_sci2_note_failure("cleanup");
    assert(!strcmp(kui_sci2_failure(),"DMA short"));
    kui_sci2_reset_failure();
    assert(!*kui_sci2_failure());
    for(enum operation op=NEW_CAPTURE;op<=SAVED_RESUME;++op) {
        for(enum fault f=NORMAL;f<=RESTORE_RELEASE;++f) {
            if(op!=NEW_CAPTURE && f==NO_DEVICE) continue; /* Already connected. */
            pid_t child=fork();
            assert(child>=0);
            if(!child) {run(op,f);_exit(0);}
            int status;
            assert(waitpid(child,&status,0)==child);
            if(!WIFEXITED(status) || WEXITSTATUS(status)) {
                fprintf(stderr,"SCI2 gate operation %d scenario %d failed\n",(int)op,(int)f);
                return 1;
            }
        }
    }
    s.selected=KUI_STORAGE_SCIF;
    saved_refused();
    s.selected=KUI_STORAGE_SCI;
    s.pending=true;
    saved_refused();
    s.pending=false;
    s.poison=true;
    saved_refused();
    s.poison=false;
    /* A fault left by the preceding settings read must be observed before
     * another legacy acquisition can clear the release latch. */
    s.faulted=true;
    assert(kui_sci2_storage_blocked());
    s.faulted=false;
    kui_sci2_reset_failure();
    assert(!strcmp(kui_sci2_failure(),"SCI restore GPIO"));
    assert(kui_sci2_storage_blocked());
    assert(!kui_sci2_capture_open() && !kui_sci2_legacy_open(0));
    assert(!s.attempts && !s.trials && !s.opens);
    puts("PASS SCI2 gate: new, saved read-only and writable leases, Stop, card restoration and storage lockout");
    return 0;
}
