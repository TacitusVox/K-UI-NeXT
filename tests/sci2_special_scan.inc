/* SPDX-License-Identifier: GPL-3.0-only */
/* Real Games scan and media workers. Simulate only the shared card API,
 * with no legacy connect, transfer or restore symbols linked. The native
 * session suite separately checks live CID and partition qualification. */
#include "games_scan_storage.h"
#include "storage_session.h"
#include "sci2_check.h"
#include "sci2_gate.h"
#include "kui/media.h"
#include "kui/music.h"
#include "kui/storage.h"

static void game(struct kui_games_entry *,unsigned);
static void reset(void);
static bool stop(void);
enum scan_fault {
    CLEAN, TIMEOUT, TWICE, CRC, WRITE, MUTATED, ONLINE, CHANGED, REPORT_SWAP, FINAL_SYNC,
    BUSY, UNMOUNT
};
static struct {
    enum scan_fault fault;
    struct kui_storage_session *owner;
    FATFS *mount;
    const char *error;
    uint64_t epoch;
    unsigned attempts,retries,reopens,publishes;
    bool halted,paused,preview;
} card;

unsigned kui_storage_selected(void) {return KUI_STORAGE_SCI;}
bool kui_cancelled(void) {return state.stopped;}
bool kui_sci2_storage_faulted(void) {return card.halted;}
bool kui_sci2_storage_blocked(void) {return card.owner || card.halted;}
const char *kui_sci2_failure(void) {return card.error?card.error:"";}
void kui_sci2_halt(const char *reason) {card.halted=true;card.error=reason;}
void kui_music_status_copy(struct kui_music_status *s) {s->playing=!card.paused;}
void kui_music_pause(void) {assert(!card.owner && card.halted && !card.paused);card.paused=true;}
bool kui_sci2_preview_wait(bool enable) {
    assert(card.owner && card.preview!=enable);card.preview=enable;return false;
}
uint64_t kui_media_mutation_epoch(void) {return card.epoch;}
bool kui_media_read_cache_suspend(void *buf,struct kui_media_read_cache_saved *out) {
    (void)buf;(void)out;return false;
}

bool kui_mount(FATFS *fs,kui_log_fn log) {
    (void)log;
    assert(card.owner && !card.mount && !card.error);
    if(state.fail_mount)return false;
    card.mount=fs;fs->fs_type=FS_EXFAT;state.opened_sd=true;
    return true;
}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {
    assert(!fs && card.owner && !strcmp(path,"0:") && !opt);
    if(card.mount)card.mount->fs_type=0;
    card.mount=NULL;state.opened_sd=false;
    return card.fault==UNMOUNT?FR_DISK_ERR:FR_OK;
}
FRESULT f_stat(const TCHAR *path,FILINFO *info) {
    (void)info;
    assert(card.mount && !card.error && !strncmp(path,"0:",2));
    return state.absent && !strcmp(path+2,state.absent)?FR_NO_FILE:FR_OK;
}
const char *kui_storage_session_open_media(struct kui_storage_session *s,bool writable) {
    assert(!card.owner && writable && !card.halted && !card.mount && !card.error);
    if(card.fault==BUSY) return "Drive busy";
    card.owner=s;s->connected=s->sci2=true;
    return NULL;
}
const char *kui_storage_session_open_report(struct kui_storage_session *s) {
    (void)s;assert(0); /* Never lose the pin to a new unrelated session. */
    return "unexpected";
}
const char *kui_storage_session_close(struct kui_storage_session *s) {
    assert(card.owner==s && !card.preview);
    if(state.online)assert(state.opens==state.ends);
    if(card.mount)(void)f_mount(NULL,"0:",0);
    if(card.fault==FINAL_SYNC)kui_sci2_halt("report sync failure");
    card.owner=NULL;*s=(struct kui_storage_session){0};
    ++state.releases;
    return card.error;
}
const char *kui_storage_session_retry_read(struct kui_storage_session *s,uint64_t before) {
    assert(card.owner==s && !card.preview && !card.mount && !state.stopped && !state.opens);
    assert(!card.retries && !strcmp(card.error,KUI_SCAN_READ_TIMEOUT) && card.epoch==before+1u);
    ++card.retries;
    if(card.fault==CHANGED) {
        kui_sci2_halt("volume changed");
        return kui_storage_session_close(s);
    }
    card.error=NULL;
    return NULL;
}
const char *kui_storage_session_reopen_report(struct kui_storage_session *s) {
    assert(card.owner==s && !card.preview && !card.mount && !card.error);
    if(state.online)assert(state.opens==state.ends);
    ++card.reopens;
    if(card.fault==REPORT_SWAP) {
        kui_sci2_halt("card changed");
        return kui_storage_session_close(s);
    }
    return NULL;
}
static void check_report(const char *status) {
    assert(card.owner && card.reopens==card.publishes+1 && !card.error);
    if(state.stopped)assert(!strcmp(status,"Stopped"));
    assert(!kui_games_scan_prepare_report()); /* No second handoff. */
    assert(kui_games_storage_open(NULL)==KUI_GAMES_STORAGE_NO_CARD);
    assert(kui_games_storage_open_report(NULL)==KUI_GAMES_STORAGE_OK);
    assert(kui_games_storage_release());
    ++card.publishes;
}

static bool fail_lookup(enum kui_media_kind kind,kui_media_connect_fn connect,void *ctx) {
    assert(kui_games_scan_active() && card.owner && !card.error);
    assert(card.preview==(kind==KUI_MEDIA_PREVIEW));
    assert(kui_games_storage_open(NULL)==KUI_GAMES_STORAGE_OK);
    ++card.attempts;
    if(card.fault<TIMEOUT || card.fault>CHANGED ||
       (card.attempts>1 && card.fault!=TWICE))return false;
    if(card.fault==ONLINE)assert(connect(ctx));
    card.error=card.fault==CRC?"SCI2 read / CRC":card.fault==WRITE?"SCI2 write / timeout":KUI_SCAN_READ_TIMEOUT;
    card.epoch+=card.fault==MUTATED?2u:1u;
    return true;
}

static void native_cases(void) {
    struct kui_games_media_job job={.kinds=KUI_GAMES_MEDIA_PREVIEW,.route=KUI_INTERNET_BBA};
    struct kui_app_status status;
    game(&job.selected,12);
    /* A warm browser must give up its own connection before a local
     * cover scan. Refresh changes only the filesystem, never the owner. */
    reset();
    assert(kui_games_storage_open(NULL)==KUI_GAMES_STORAGE_OK);
    struct kui_storage_session *browser=card.owner;
    assert(!kui_games_scan_end() && !kui_games_scan_prepare_report());
    assert(card.owner==browser && card.mount && !state.releases && !card.paused);
    assert(kui_games_scan_begin(NULL) && card.owner && card.owner!=browser && state.releases==1);
    assert(!kui_games_scan_begin(NULL)); /* A second begin cannot steal the scan. */
    assert(kui_games_storage_open(NULL)==KUI_GAMES_STORAGE_OK);
    uint64_t serial=kui_games_storage_session();
    assert(kui_games_storage_refresh(NULL)==KUI_GAMES_STORAGE_OK && kui_games_storage_session()!=serial);
    assert(!kui_games_scan_end() && !card.owner && !card.mount && state.releases==2);
    assert(!kui_games_scan_end() && !kui_games_scan_prepare_report() && state.releases==2);
    for(enum scan_fault f=TIMEOUT;f<=UNMOUNT;f++) {
        reset();
        memset(&card,0,sizeof(card));
        card.fault=f;card.epoch=UINT64_C(0x100000001);
        state.cached=1;
        kui_games_media_run(&job,&status,NULL,stop,NULL);
        assert(!card.owner && !card.mount && !card.preview && !kui_games_scan_active());
        assert(card.retries==(unsigned)(f==TIMEOUT || f==TWICE || f==CHANGED));
        assert(card.attempts==(f==BUSY?0u:f==TIMEOUT || f==TWICE?2u:1u));
        assert(card.reopens==(unsigned)(f==TIMEOUT || f==REPORT_SWAP || f==FINAL_SYNC));
        assert(card.publishes==(unsigned)(f==TIMEOUT || f==FINAL_SYNC));
        assert(card.halted==card.paused);
        assert(state.releases==(unsigned)(f!=BUSY));
        assert(!kui_games_scan_prepare_report() && !kui_games_scan_read_retry(NULL,card.epoch-1u));
        assert((kui_games_scan_end()!=NULL)==card.halted && state.releases==(unsigned)(f!=BUSY));
        if(f==TIMEOUT) {
            assert(status.passed && !strcmp(state.report_state,"Completed (SD retry)"));
        } else {
            assert(status.complete && !status.passed && !status.stopped && status.errors==1 && !state.report_state[0]);
            if(card.halted)assert(strstr(status.message,"Power off"));
        }
    }
    memset(&card,0,sizeof(card));
    puts("PASS native scan ownership, one read retry, write refusal, pinned report and sync failures");
}
