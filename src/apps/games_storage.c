/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/games_storage.h"
#include "kui/destination.h"
#include "platform.h"
#include "storage_session.h"
#include "kui/media.h"
#include "kui/hash.h"
#include "kui/storage.h"
#include "diskio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "games_scan_storage.h"
#if KUI_SCI2_NETWORK_GUI
#include "kui/cd_audio.h"
#include "kui/music.h"
#include "kui/vmu_backing.h"
#include "sci2_gate.h"
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_check.h"
#endif
#endif

/* The mounted work area must outlive each job while the session is open. */
static FATFS fs;
static struct kui_storage_session local;
static bool open_session,held;
static unsigned jobs;
static uint64_t mount_serial;
/* About 1,500 covers' worth of exFAT directory entries plus FAT sectors.
 * Allocated on first lookup and freed when the session is released. */
#define LOOKUP_SECTORS 400u
#define LOOKUP_BYTES (LOOKUP_SECTORS*(512u+sizeof(uint32_t)))
static void *lookup_scratch;
static struct kui_media_read_cache_saved lookup_saved;
/* Open scopes. A helper may open its own scope inside its caller's: only
 * the outermost end puts the sectors away for the next scope. */
static unsigned lookup_depth;
void kui_games_storage_lookup_discard(void) {
    struct kui_media_read_cache_saved ignored;
    (void)kui_media_read_cache_suspend(lookup_scratch,&ignored);
    free(lookup_scratch);lookup_scratch=NULL;memset(&lookup_saved,0,sizeof(lookup_saved));
    lookup_depth=0;
}
void kui_games_storage_lookup_begin(void) {
    /* A write inside a scope ends the memo; any later begin restarts it. */
    ++lookup_depth;
    if(!open_session || !fs.fs_type || kui_media_read_cache_active()) return;
    if(!lookup_scratch) {
        lookup_scratch=aligned_alloc(32u,LOOKUP_BYTES);
        memset(&lookup_saved,0,sizeof(lookup_saved));
        if(!lookup_scratch) return;
    }
    if(!kui_media_read_cache_resume(&lookup_saved))
        (void)kui_media_read_cache_begin(lookup_scratch,LOOKUP_BYTES);
}
void kui_games_storage_lookup_end(void) {
    /* The memo runs only inside a counted scope, so the ends of scopes that
     * a discard already closed have nothing to stop or to save. */
    if(!lookup_depth || --lookup_depth) return;
    if(lookup_scratch && !kui_media_read_cache_suspend(lookup_scratch,&lookup_saved))
        memset(&lookup_saved,0,sizeof(lookup_saved));
}

#if KUI_SCI2_NETWORK_GUI
/* A scan can release or refresh its FatFs view between operations. Keep
 * the bus pinned even across those remounts, until the adapter is down. */
static struct {
#if KUI_SCI2_SPECIAL_GUI
    struct kui_storage_session card;
    bool retried, reporting;
#endif
    bool owned, failed;
    const char *problem;
} scan_bus;
static char scan_error[96];

bool kui_games_scan_active(void) {return scan_bus.owned;}
bool kui_games_scan_faulted(void) {
#if KUI_SCI2_SPECIAL_GUI
    if(kui_sci2_storage_faulted()) return true;
#endif
    return scan_bus.problem || scan_bus.failed || (scan_bus.owned && *kui_sci2_failure());
}

bool kui_games_scan_begin(kui_log_fn log) {
    if(scan_bus.owned || scan_bus.problem) return false;
    /* A held browser mount may itself own SCI2. End it before asking
     * the scan to acquire the card, even on explicit refresh. */
    if(!kui_games_storage_release()) {
        scan_bus.problem="Cannot release browsing storage";
        return false;
    }
    if(kui_sci2_storage_blocked()) {
        scan_bus.problem="SCI2 storage blocked";
        return false;
    }
#if KUI_SCI2_SPECIAL_GUI
    unsigned target=kui_storage_selected();
    if(target!=KUI_STORAGE_SCI && target!=KUI_STORAGE_AUTO) return true;
    /* The media session qualifies SCI2 from the first sector. A refused
     * optical interlock or failed qualification must end the job here. */
    const char *problem=kui_storage_session_open_media(&scan_bus.card,true);
    if(problem) {
        if(!kui_storage_session_stopped(problem)) scan_bus.problem=problem;
        return false;
    }
    if(!scan_bus.card.sci2) {
        /* AUTO may have resolved to SCIF or IDE. Return these transports
         * to normal per-job mounts, without advertising an SCI2 lease. */
        scan_bus.problem=kui_storage_session_close(&scan_bus.card);
        if(!scan_bus.problem && target==KUI_STORAGE_SCI)
            scan_bus.problem="SCI storage selection changed";
        return !scan_bus.problem;
    }
    scan_bus.owned=true;
#else
    if(kui_storage_selected()!=KUI_STORAGE_SCI || kui_cd_audio_owns_drive() ||
       kui_disc_reset_required() || kui_disc_read_pending(NULL)) return true;
    if(!kui_sd_connect()) {
        scan_bus.problem="Cannot prepare SCI storage";
        return false;
    }
    if(kui_storage_active()!=KUI_STORAGE_SCI) {
        kui_sd_disconnect();
        scan_bus.problem="SCI storage selection changed";
        return false;
    }
    kui_sci2_reset_failure();
    /* As in BBA FTP, consume the unmounted SCI connection even on error.
     * Use G2-safe reads from the first comparison through the last write. */
    scan_bus.owned=kui_sci2_ftp_open();
    if(!scan_bus.owned) {
        if(!kui_cancelled() || *kui_sci2_failure()) scan_bus.problem="SCI2 storage check failed";
        return false;
    }
#endif
    if(log) log("Games scan: SCI2 volume verified, guarded reads and isolated writes");
    return true;
}

bool kui_games_scan_read_retry(kui_log_fn log,uint64_t before) {
    /* diskio invalidates the device and advances the epoch once for the
     * failed read. A write attempt, extra error or device change in the
     * same lookup disqualifies it. Never retry an ambiguous transfer. */
    if(!scan_bus.owned || scan_bus.problem || scan_bus.failed || kui_cancelled() ||
       strcmp(kui_sci2_failure(),KUI_SCAN_READ_TIMEOUT) ||
       kui_media_mutation_epoch()!=before+1u) return false;
#if KUI_SCI2_SPECIAL_GUI
    if(scan_bus.retried || scan_bus.reporting || !kui_games_storage_release()) return false;
    scan_bus.retried=true;
    scan_bus.problem=kui_storage_session_retry_read(&scan_bus.card,before);
    scan_bus.owned=!scan_bus.problem;
    if(scan_bus.problem) return false;
#else
    const struct kui_vmu_sd_identity *id=kui_sci2_expected_card();
    if(!id || !id->sectors || !kui_media_volume()->count) return false;
    struct kui_vmu_sd_identity previous=*id;
    struct kui_volume volume=*kui_media_volume();
    if(!kui_games_storage_release()) return false;

    /* A failed read makes close return false even after the original
     * card was safely restored. Unmount, release, CID and restoration
     * faults latch the gate. Never clear a blocked bus or resume on SCI. */
    (void)kui_sci2_capture_close();
    scan_bus.owned=false;
    scan_bus.problem=KUI_SCAN_READ_TIMEOUT;
    if(kui_sci2_storage_blocked() || kui_cancelled() || kui_storage_selected()!=KUI_STORAGE_SCI ||
       kui_cd_audio_owns_drive() || kui_disc_reset_required() || kui_disc_read_pending(NULL) ||
       !kui_sd_connect()) return false;
    if(kui_storage_active()!=KUI_STORAGE_SCI) {
        kui_sd_disconnect();
        return false;
    }
    kui_sci2_reset_failure();
    scan_bus.owned=kui_sci2_ftp_open();
    if(!scan_bus.owned) return false;
    /* Reopening verifies both drivers against each other. Also tie the
     * new handoff to the earlier one before mounting or resuming work. */
    id=kui_sci2_expected_card();
    const struct kui_volume *now=kui_media_volume();
    if(!id || id->sectors!=previous.sectors || id->high_capacity!=previous.high_capacity ||
       memcmp(id->cid,previous.cid,sizeof(previous.cid)) || now->start!=volume.start ||
       now->count!=volume.count || now->partitioned!=volume.partitioned) {
        scan_bus.problem="SCI2 card or volume changed";
        return false;
    }
    if(kui_cancelled()) return false;
    scan_bus.problem=NULL;
#endif
    if(log) log("Games scan: SCI2 card verified. Retrying SD lookup.");
    return true;
}

#if KUI_SCI2_SPECIAL_GUI
bool kui_games_scan_prepare_report(void) {
    if(!scan_bus.owned || scan_bus.reporting || kui_games_scan_faulted()) return false;
    /* Network and file handles must be gone. Close and synchronize the
     * writer before any report rename. Stop may preserve completed work,
     * but only on a fresh qualified view of this same card and volume. */
    if(!kui_games_storage_release()) return false;
    scan_bus.problem=kui_storage_session_reopen_report(&scan_bus.card);
    scan_bus.owned=scan_bus.reporting=!scan_bus.problem;
    return scan_bus.reporting;
}
#endif

const char *kui_games_scan_end(void) {
    if(scan_bus.owned) {
        kui_games_storage_lookup_discard();
        open_session=false;
#if KUI_SCI2_SPECIAL_GUI
        scan_bus.problem=kui_storage_session_close(&scan_bus.card);
        if(!scan_bus.problem && (scan_bus.failed || *kui_sci2_failure()))
#else
        if(!kui_sci2_capture_close() || scan_bus.failed || *kui_sci2_failure())
#endif
            scan_bus.problem="SCI2 storage error";
    }
#if KUI_SCI2_SPECIAL_GUI
    /* A second end, or a refused nested job, must not mistake another
     * healthy session for a power-off latch or interrupt its music. */
    bool blocked=kui_sci2_storage_faulted();
#else
    bool blocked=kui_sci2_storage_blocked();
#endif
    const char *problem=scan_bus.problem;
    if(blocked || problem) {
        const char *why=kui_sci2_failure();
        snprintf(scan_error,sizeof(scan_error),"%s%.60s",blocked?"Power off. SCI2 ":"",
                 ((blocked || scan_bus.owned) && *why)?why:problem?problem:"storage unavailable");
        problem=scan_error;
    }
    /* Normal scans and retries share the guarded receive path with music.
     * Only a power-off fault should interrupt current playback. */
    if(blocked) {
        struct kui_music_status music;
        kui_music_status_copy(&music);
        if(music.playing) kui_music_pause();
    }
    memset(&scan_bus,0,sizeof(scan_bus));
    return problem;
}
#endif

static enum kui_games_storage_result open_volume(kui_log_fn log,bool report) {
#if KUI_SCI2_NETWORK_GUI
    if(kui_games_scan_faulted())
        return KUI_GAMES_STORAGE_NO_CARD;
#if KUI_SCI2_SPECIAL_GUI
    if(scan_bus.reporting && !report) return KUI_GAMES_STORAGE_NO_CARD;
#endif
#endif
    /* FatFs clears fs_type when anything else mounts or unmounts "0:", or
     * when a remount after a media error fails. Every other job disconnects
     * after its unmount, so a cleared session starts again from a new connect. */
    if(open_session && fs.fs_type) return KUI_GAMES_STORAGE_OK;
    if(open_session && !kui_games_storage_release()) return KUI_GAMES_STORAGE_NO_MOUNT;
#if KUI_SCI2_NETWORK_GUI
    if(scan_bus.owned) {
        if(!kui_mount(&fs,log)) {
            scan_bus.failed=true;
            return KUI_GAMES_STORAGE_NO_MOUNT;
        }
    } else
#endif
    {
        /* Browsing caches and update downloads can write. Keep this same
         * checked mount across menu reads, including music and previews. */
#if KUI_SCI2_STORAGE_GUI
        const char *problem=report?kui_storage_session_open_report(&local):
                                   kui_storage_session_open_media(&local,true);
#else
        (void)report;
        const char *problem=kui_storage_session_open_media(&local,true);
#endif
        if(problem) {
            if(log) log("Menu storage: %s",problem);
            return KUI_GAMES_STORAGE_NO_CARD;
        }
        if(!kui_mount(&fs,log)) {
            (void)kui_storage_session_close(&local);
            return KUI_GAMES_STORAGE_NO_MOUNT;
        }
    }
    if(++mount_serial==0)++mount_serial;
    open_session=true;
    return KUI_GAMES_STORAGE_OK;
}
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    return open_volume(log,false);
}
#if KUI_SCI2_STORAGE_GUI
enum kui_games_storage_result kui_games_storage_open_report(kui_log_fn log) {
    return open_volume(log,true);
}
#endif
bool kui_games_storage_release(void) {
    kui_games_storage_lookup_discard();
    if(!open_session) return true;
    open_session=false;
#if KUI_SCI2_NETWORK_GUI
    if(scan_bus.owned) {
        bool ok=f_mount(NULL,"0:",0)==FR_OK;
        if(!ok) {
            scan_bus.failed=true;
#if KUI_SCI2_SPECIAL_GUI
            kui_sci2_halt("SCI2 Games unmount failed");
#endif
        }
        return ok;
    }
#endif
    return !kui_storage_session_close(&local);
}
enum kui_games_storage_result kui_games_storage_refresh(kui_log_fn log) {
    if(open_session && !kui_games_storage_release())return KUI_GAMES_STORAGE_NO_MOUNT;
    open_session=false;
    return kui_games_storage_open(log);
}
bool kui_games_storage_done(bool keep) {
    if(!open_session) return true;
    ++jobs;
    return held && keep?true:kui_games_storage_release();
}
bool kui_games_storage_absent(const char *path,kui_log_fn log) {
    char card[KUI_DEST_PATH_CAP+2u];
    int n=path?snprintf(card,sizeof(card),"0:%s",path):-1;
    if(n<0 || (size_t)n>=sizeof(card) || kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK) return false;
    FILINFO info;
    FRESULT r=f_stat(card,&info);
    bool gone=r==FR_NO_FILE || r==FR_NO_PATH;
    return kui_games_storage_done(gone || r==FR_OK) && gone;
}
void kui_games_storage_hold(bool hold) {held=hold;}
bool kui_games_storage_active(void) {return open_session;}
uint64_t kui_games_storage_session(void) {return open_session && fs.fs_type?mount_serial:0;}
unsigned kui_games_storage_jobs(void) {return jobs;}

static void put32(uint8_t *p,uint32_t n) {for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(n>>(8*i));}
/* Bind display data to the mounted filesystem's stable BPB identity. The
 * transport's mounted view is already partition-bounded by diskio.c. Avoid
 * exFAT's mutable volume flags/percent-in-use and FAT32's free-space hints.
 * This is a consistency fence, not detection of arbitrary host-side edits. */
bool kui_games_storage_identity(uint8_t out[32]) {
    const struct kui_volume *volume=kui_media_volume();uint8_t boot[512];
    if(!volume || !volume->count || disk_read(0,boot,0,1)!=RES_OK)return false;
    memset(out,0,32);put32(out,kui_storage_active());put32(out+4,volume->start);put32(out+8,volume->count);
    if(!memcmp(boot+3,"EXFAT   ",8)) {
        put32(out+12,2);memcpy(out+16,boot+100,4); /* serial */
        put32(out+20,kui_crc32(0,boot+64,36)); /* offsets/length/FAT/heap/root */
        memcpy(out+24,boot+108,4); /* sector/cluster shifts/FAT count/drive */
    } else if(!memcmp(boot+82,"FAT32   ",8)) {
        put32(out+12,1);memcpy(out+16,boot+67,4);
        put32(out+20,kui_crc32(0,boot+11,53)); /* BPB through FSInfo/backups */
    } else return false;
    put32(out+28,kui_crc32(0,out,28));return true;
}
