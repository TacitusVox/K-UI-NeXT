/* SPDX-License-Identifier: GPL-3.0-only */
/* Real Games worker, simulated transport boundaries. The separate gate
 * test covers card comparison, ownership transfer and device restore. */
#include "games_scan_storage.h"
#include "kui/cd_audio.h"
#include "kui/games_storage.h"
#include "kui/media.h"
#include "kui/music.h"
#include "kui/storage.h"
#include "kui/vmu_backing.h"
#include "platform.h"
#include "sci2_gate.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned selected=KUI_STORAGE_SCI, active=KUI_STORAGE_SCI;
static bool audio,reset,pending,playing,legacy,leased,blocked;
static bool no_card,refuse,cancel_handoff,cancelled,fail_mount,fail_unmount,fail_close;
static const char *reason="";
static const char timeout[]="SCI2 read / timeout";
static uint64_t epoch;
static struct kui_vmu_sd_identity card, next_card;
static struct kui_volume volume, next_volume;
static FATFS *mounted;
static char events[256];
static void record(const char *event) {
    assert(strlen(events)+strlen(event)+2 <= sizeof(events));
    if(*events) strcat(events," ");
    strcat(events,event);
}
static void expect(const char *order) {
    if(strcmp(events,order)) fprintf(stderr,"expected [%s], got [%s]\n",order,events);
    assert(!strcmp(events,order));
    events[0]=0;
}

unsigned kui_storage_selected(void) {return selected;}
unsigned kui_storage_active(void) {return active;}
bool kui_cd_audio_owns_drive(void) {return audio;}
bool kui_disc_reset_required(void) {return reset;}
bool kui_disc_read_pending(void *ctx) {assert(!ctx);return pending;}
bool kui_cancelled(void) {return cancelled;}
void kui_music_status_copy(struct kui_music_status *out) {out->playing=playing;}
void kui_music_pause(void) {assert(playing && blocked && !leased);playing=false;record("pause");}
void kui_music_resume(void) {assert(0);}
bool kui_media_read_cache_suspend(void *ptr,struct kui_media_read_cache_saved *out) {
    (void)ptr;(void)out;return false;
}
bool kui_sd_connect(void) {
    assert(!legacy && !leased && !blocked);
    record("connect");legacy=!no_card;return legacy;
}
void kui_sd_disconnect(void) {
    assert(legacy && !leased && !mounted);
    legacy=false;record("disconnect");
}
bool kui_mount(FATFS *fs,kui_log_fn log) {
    (void)log;
    assert(!mounted && (legacy!=leased));
    record("mount");
    if(fail_mount)return false;
    mounted=fs;fs->fs_type=FS_FAT32;return true;
}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {
    assert(!fs && !strcmp(path,"0:") && !opt);
    record("unmount");
    if(fail_unmount)return FR_DISK_ERR;
    if(mounted) mounted->fs_type=0;
    mounted=NULL;return FR_OK;
}
bool kui_sci2_storage_blocked(void) {return leased || blocked;}
const char *kui_sci2_failure(void) {return reason;}
void kui_sci2_reset_failure(void) {assert(!blocked && !leased);reason="";}
uint64_t kui_media_mutation_epoch(void) {return epoch;}
const struct kui_volume *kui_media_volume(void) {return &volume;}
const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {
    return leased && card.sectors ? &card : NULL;
}
bool kui_sci2_ftp_open(void) {
    assert(legacy && !mounted && !leased && !*reason);
    record("handoff");legacy=false;
    if(refuse){reason="volume mismatch";return false;}
    if(cancel_handoff){cancelled=true;return false;}
    card=next_card;volume=next_volume;
    leased=true;return true;
}
bool kui_sci2_capture_close(void) {
    assert(leased);
    bool ok=f_mount(NULL,"0:",0)==FR_OK;
    /* Like the real gate, destroy the previous pin and volume even
     * when the next handoff will reuse the very same structures. */
    memset(&card,0,sizeof(card));
    memset(&volume,0,sizeof(volume));
    leased=false;record("close");
    if(fail_close){blocked=true;if(!*reason)reason="DMA release";return false;}
    return ok && !*reason;
}

static void open_ok(void) {assert(kui_games_storage_open(NULL)==KUI_GAMES_STORAGE_OK);}
static void refused(void) {assert(kui_games_storage_open(NULL)==KUI_GAMES_STORAGE_NO_CARD);}
static void finish(bool ok) {
    assert((kui_games_scan_end()==NULL)==ok);
    assert(!kui_games_scan_active() && !kui_games_storage_session());
    assert(!mounted && !legacy && !leased);
}

static void scan_and_cancel(void) {
    kui_games_storage_hold(true);
    playing=true;
    open_ok();
    assert(kui_games_storage_done(true) && mounted);
    assert(kui_games_scan_begin(NULL) && kui_games_scan_active());
    assert(!kui_games_storage_active() && !kui_games_scan_begin(NULL));
    expect("connect mount unmount disconnect connect handoff");
    open_ok();
    uint64_t first=kui_games_storage_session();
    assert(first && kui_games_storage_done(true));
    open_ok();
    assert(kui_games_storage_session()==first);
    assert(kui_games_storage_refresh(NULL)==KUI_GAMES_STORAGE_OK);
    assert(kui_games_storage_session() && kui_games_storage_session()!=first);
    assert(kui_games_storage_done(false) && !mounted && leased);
    open_ok();
    expect("mount unmount mount unmount mount");
    finish(true);
    expect("unmount close");
    assert(playing);
    /* A manual Stop during a scan must survive a successful close. */
    assert(kui_games_scan_begin(NULL) && playing);
    open_ok();
    playing=false;
    finish(true);
    assert(!playing);
    expect("connect handoff mount unmount close");
    /* A cancelled job may already have unmounted before closing the lease. */
    playing=false;
    assert(kui_games_scan_begin(NULL));
    open_ok();
    assert(kui_games_storage_release() && leased);
    finish(true);
    expect("connect handoff mount unmount unmount close");
    assert(!playing);
    kui_games_storage_hold(false);
}

static void ineligible(void) {
    assert(kui_games_scan_begin(NULL) && !kui_games_scan_active());
    reason=timeout;epoch=1;
    assert(!kui_games_scan_read_retry(NULL,0));
    reason="";
    expect("");
    open_ok();
    assert(kui_games_storage_done(true));
    finish(true);
    expect("connect mount unmount disconnect");
}

static uint64_t begin_timeout(void) {
    assert(playing && !blocked);
    next_card=(struct kui_vmu_sd_identity){.sectors=65536,.cid={0xab,0xcd},.high_capacity=true};
    next_volume=(struct kui_volume){.start=2048,.count=60000,.partitioned=true};
    assert(kui_games_scan_begin(NULL) && kui_games_scan_active());
    open_ok();
    expect("connect handoff mount");
    /* The failed disk_read is the only mutation in the normal case. */
    epoch=UINT64_C(0x100000000);
    reason=timeout;
    return epoch-1;
}

static void retry_read(void) {
    uint64_t before=begin_timeout();
    uint64_t first=kui_games_storage_session();
    /* An asset failure normally closes its FatFs view before returning. */
    assert(kui_games_storage_done(false) && !mounted && leased);
    assert(kui_games_scan_read_retry(NULL,before));
    assert(kui_games_scan_active() && playing && !*reason);
    open_ok();
    assert(kui_games_storage_session()!=first);
    expect("unmount unmount close connect handoff mount");
    finish(true);
    expect("unmount close");

    /* No reopening after a write, a stale error, a CRC fault, a user
     * stop, or a failed filesystem release. Never clear the first fault. */
    before=begin_timeout();
    assert(!kui_games_scan_read_retry(NULL,before-1));
    assert(!kui_games_scan_read_retry(NULL,before+1));
    reason="SCI2 read / CRC";
    assert(!kui_games_scan_read_retry(NULL,before));
    reason="SCI2 write timeout";
    assert(!kui_games_scan_read_retry(NULL,before));
    reason=timeout;
    cancelled=true;
    assert(!kui_games_scan_read_retry(NULL,before));
    cancelled=false;
    assert(reason==timeout && leased && mounted && playing);
    card.sectors=0;
    assert(!kui_games_scan_read_retry(NULL,before));
    card=next_card;volume.count=0;
    assert(!kui_games_scan_read_retry(NULL,before));
    volume=next_volume;
    expect("");
    fail_unmount=true;
    assert(!kui_games_storage_release());
    fail_unmount=false;
    assert(!kui_games_scan_read_retry(NULL,before));
    refused();finish(false);
    expect("unmount unmount close");

    /* Reject every independently changed field, including a different
     * CID with identical geometry and a moved volume on the same card. */
    for(unsigned change=0;change<6;change++) {
        before=begin_timeout();
        switch(change) {
        case 0: next_card.cid[15]++;break;
        case 1: next_card.sectors++;break;
        case 2: next_card.high_capacity=false;break;
        case 3: next_volume.start++;break;
        case 4: next_volume.count--;break;
        case 5: next_volume.partitioned=false;break;
        }
        assert(!kui_games_scan_read_retry(NULL,before));
        refused();finish(false);
        expect("unmount unmount close connect handoff unmount close");
    }

    before=begin_timeout();
    no_card=true;
    assert(!kui_games_scan_read_retry(NULL,before));
    no_card=false;refused();finish(false);
    expect("unmount unmount close connect");
    before=begin_timeout();
    refuse=true;
    assert(!kui_games_scan_read_retry(NULL,before));
    refuse=false;refused();finish(false);
    expect("unmount unmount close connect handoff");
    before=begin_timeout();
    selected=KUI_STORAGE_AUTO;
    assert(!kui_games_scan_read_retry(NULL,before));
    selected=KUI_STORAGE_SCI;refused();finish(false);
    expect("unmount unmount close");
    before=begin_timeout();
    active=KUI_STORAGE_SCIF;
    assert(!kui_games_scan_read_retry(NULL,before));
    active=KUI_STORAGE_SCI;refused();finish(false);
    expect("unmount unmount close connect disconnect");

    /* An unsafe close preserves the first fault and never resumes music,
     * reconnects, or attempts to use a different driver. */
    before=begin_timeout();
    fail_close=true;
    assert(!kui_games_scan_read_retry(NULL,before));
    assert(blocked && !leased);
    refused();
    const char *error=kui_games_scan_end();
    assert(error && strstr(error,"Power off") && strstr(error,timeout));
    expect("unmount unmount close pause");
    assert(!playing);
    /* Simulate the next boot for the remaining independent cases. */
    blocked=fail_close=false;reason="";playing=true;
}

int main(void) {
    scan_and_cancel();
    selected=KUI_STORAGE_SCIF;ineligible();
    selected=KUI_STORAGE_IDE;ineligible();
    selected=KUI_STORAGE_AUTO;ineligible();
    selected=KUI_STORAGE_SCI;
    audio=true;ineligible();audio=false;
    reset=true;ineligible();reset=false;
    pending=true;ineligible();pending=false;

    playing=true;
    retry_read();
    no_card=true;
    assert(!kui_games_scan_begin(NULL));refused();finish(false);
    expect("connect");no_card=false;
    active=KUI_STORAGE_SCIF;
    assert(!kui_games_scan_begin(NULL));refused();finish(false);
    expect("connect disconnect");active=KUI_STORAGE_SCI;
    refuse=true;
    assert(!kui_games_scan_begin(NULL));refused();finish(false);
    expect("connect handoff");refuse=false;
    cancel_handoff=true;
    assert(!kui_games_scan_begin(NULL));finish(true);
    expect("connect handoff");cancel_handoff=cancelled=false;

    assert(kui_games_scan_begin(NULL));
    fail_mount=true;
    assert(kui_games_storage_open(NULL)==KUI_GAMES_STORAGE_NO_MOUNT);
    fail_mount=false;refused();finish(false);
    expect("connect handoff mount unmount close");
    assert(kui_games_scan_begin(NULL));open_ok();
    fail_unmount=true;
    assert(kui_games_storage_refresh(NULL)==KUI_GAMES_STORAGE_NO_MOUNT);
    fail_unmount=false;refused();finish(false);
    expect("connect handoff mount unmount unmount close");

    /* A clean close cannot erase an I/O failure on the held mount. */
    assert(kui_games_scan_begin(NULL));open_ok();
    reason="read failure";refused();
    const char *error=kui_games_scan_end();
    assert(error && strstr(error,"read failure"));
    expect("connect handoff mount unmount close");

    assert(kui_games_scan_begin(NULL));open_ok();
    fail_close=true;
    error=kui_games_scan_end();
    assert(error && strstr(error,"Power off") && strstr(error,"DMA release"));
    expect("connect handoff mount unmount close pause");
    assert(!playing && !kui_games_scan_active() && !kui_games_storage_active());
    assert(!kui_games_scan_begin(NULL));refused();
    error=kui_games_scan_end();
    assert(error && strstr(error,"DMA release"));
    expect("");
    puts("SCI2 Games scan storage tests passed");
    return 0;
}
