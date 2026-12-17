/* SPDX-License-Identifier: GPL-3.0-only */
/* Link production gate, session, G2 guard, partition selection and diskio.
 * Model the original card, SCI2 hardware and the caller's mount lifecycle. */
#include "sci2_gate.h"
#include "sci2_session.h"
#include "sci2_trial.h"
#include "storage_session.h"
#include "kui/cd_audio.h"
#include "kui/music.h"
#include "kui/storage_error.h"
#include "platform.h"
#include "reader.h"
#include "writer.h"
#include "sh4.h"
#include "sd_reader.h"
#include "sci_sd_bus.h"
#include "kui/vmu_backing.h"
#include "kui/media.h"
#include "diskio.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum fault {
    OK, SUPERFLOPPY, OTHER, PENDING, INVALID_ID, CANCEL_EARLY, OLD_READ, OLD_RELEASE,
    CANCEL_OLD, WRONG_CID, NEW_READ, NEW_POISON, WRONG_START, WRONG_COUNT, WRONG_BYTES,
    CANCEL_NEW, SYNC_FAILED, UNMOUNT, UNSAFE_CLOSE, RESTORE_CID, RESTORE_FAILED,
    LIVE_TIMEOUT, LIVE_TIMEOUT_UNSAFE, PREVIEW, PREVIEW_TIMEOUT,
    CROSS_DEVICE, CROSS_SCI, IDE, DRIVE_AUDIO, DRIVE_RESET, EJECTED, WRITE_TIMEOUT, LIVE_CID, RESULT_SWAP, RESULT_READ, RESULT_SYNC, END
};
enum job { NETWORK, BROWSE, EDIT, BENCH, MEDIA_READ, MEDIA_WRITE, REPORT };
enum { START=32, BLOCKS=8192 };
static const struct kui_vmu_sd_identity card={.cid={42,7},.sectors=BLOCKS,.high_capacity=true};
static struct {
    enum fault fault;
    enum job job;
    struct sci2_sh4 *port;
    bool legacy, cancel, transfer, masked, rx_locked;
    bool preview, late;
    uint64_t us;
    unsigned selected, requested, old_reads, new_reads, disconnects, restores;
    unsigned opens, closes, unmounts, writes, syncs, suspends, arms;
    unsigned pauses, resumes, connects, identities, legacy_ids;
} s;
static bool media(void) {return s.job==MEDIA_READ || s.job==MEDIA_WRITE || s.job==REPORT;}
static unsigned sectors(void) {return s.job==BROWSE || s.job==MEDIA_READ?8:64;}
static unsigned start(void) { return s.fault==SUPERFLOPPY?0:START; }
static void pinned(void) {
    const struct kui_vmu_sd_identity *p=kui_sci2_expected_card();
    assert(p && p->sectors==BLOCKS && p->high_capacity && !memcmp(p->cid,card.cid,sizeof(card.cid)));
}
void kui_log(const char *fmt,...) {(void)fmt; assert(!s.masked);}
bool kui_cancelled(void) {return s.cancel;}
bool kui_disc_read_pending(void *ctx) {assert(!ctx); return s.fault==PENDING;}
bool kui_disc_reset_required(void) {return s.fault==DRIVE_RESET;}
bool kui_cd_audio_owns_drive(void) {return s.fault==DRIVE_AUDIO;}
void kui_music_status_copy(struct kui_music_status *out) {
    *out=(struct kui_music_status){.playing=s.fault!=SUPERFLOPPY && s.pauses==s.resumes};
}
void kui_music_pause(void) {
    assert(!s.port && !s.pauses);
    assert((s.job==BENCH && s.legacy) || kui_sci2_storage_faulted());
    ++s.pauses;
}
void kui_music_resume(void) {
    assert(!s.legacy && !s.port && !kui_sci2_storage_blocked() && s.pauses && !s.resumes);
    ++s.resumes;
}
unsigned kui_storage_selected(void) {return s.selected;}
unsigned kui_storage_active(void) {
    if(s.fault==CROSS_DEVICE) return KUI_STORAGE_SCIF;
    if(s.fault==CROSS_SCI) return KUI_STORAGE_SCI;
    return s.selected;
}
bool kui_sci_sd_faulted(void) {return s.disconnects && s.fault==OLD_RELEASE;}
const char *kui_sci_sd_release_problem(void) {return "original release fault";}
uint64_t timer_us_gettime64(void) {return s.us+=10;}

static void read_sample(uint32_t lba,size_t count,uint8_t *dst,bool second) {
    pinned();
    memset(dst,0,512u*count);
    if(!lba && count==1) {
        dst[510]=0x55; dst[511]=0xaa;
        if(!start()) {
            memcpy(dst+3,"EXFAT   ",8); dst[108]=9;
        } else {
            dst[446+4]=0x0c;
            dst[446+8]=START+(second && s.fault==WRONG_START);
            dst[446+13]=16-(second && s.fault==WRONG_COUNT);
        }
    } else {
        assert(lba==start() && count==sectors() && !((uintptr_t)dst&31u));
        for(size_t i=0;i<count*512u;++i) dst[i]=(uint8_t)(i*17u+3u);
        if(second && s.fault==WRONG_BYTES) dst[512u*count-1]^=1;
        if(s.fault==(second?CANCEL_NEW:CANCEL_OLD)) s.cancel=true;
    }
}
static uint64_t capacity(void *ctx) {assert(!ctx && s.legacy);return BLOCKS;}
static int old_read(void *ctx,uint32_t lba,size_t count,uint8_t *dst) {
    assert(!ctx && s.legacy && !s.port && (!s.restores || s.job==BENCH));
    ++s.old_reads;
    read_sample(lba,count,dst,false);
    return s.fault==OLD_READ && count==sectors() ? -1:0;
}
static int no_write(void *ctx,uint32_t lba,size_t count,const uint8_t *data) {
    (void)ctx;(void)lba;(void)count;(void)data;assert(0);return -1;
}
static int no_sync(void *ctx) {(void)ctx;assert(0);return -1;}
static void connected(void) {
    assert(!s.legacy && !s.port && !kui_sci2_storage_blocked());
    s.legacy=true;
    const struct kui_media_ops media={NULL,capacity,old_read,no_write,no_sync};
    kui_media_set(&media);
}
void kui_sd_set_params(unsigned transport,bool crc) {
    if(s.legacy) {
        /* Just like sd.c, ignore requests on the still-connected device. */
        assert(s.job==BENCH && s.restores && transport==KUI_STORAGE_AUTO);
        return;
    }
    assert(crc && !s.legacy && !s.port && !s.masked);
    s.requested=transport;
}
bool kui_sd_connect(void) {
    if(s.job!=NETWORK && !s.connects++) {
        assert(s.requested==KUI_STORAGE_AUTO);
        if(s.fault==EJECTED) return false;
        connected();
        return true;
    }
    assert(s.requested==KUI_STORAGE_SCI && s.disconnects==s.restores+1 && (!s.restores || s.job==BENCH));
    pinned();
    ++s.restores;
    if(s.fault==RESTORE_FAILED) return false;
    connected();
    return true;
}
void kui_sd_disconnect(void) {
    assert(s.legacy && !s.port);
    kui_media_set(NULL);
    ++s.disconnects;
    s.legacy=false;
}
bool kui_sd_card_identity(struct kui_vmu_sd_identity *id) {
    assert(s.legacy && s.selected==KUI_STORAGE_SCI);
    *id=card;
    if(++s.legacy_ids==3 && s.fault==RESULT_SWAP) id->cid[7]^=1;
    if(s.restores && (s.fault==RESTORE_CID || s.fault==LIVE_CID)) id->cid[15]^=1;
    return s.fault!=INVALID_ID;
}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {
    assert(!fs && !strcmp(path,"0:") && !opt && (!!s.port!=s.legacy));
    if(s.legacy) assert(s.job!=NETWORK);
    ++s.unmounts;
    return s.fault==UNMOUNT?FR_DISK_ERR:FR_OK;
}
bool kui_sci2_trial(uint64_t n,bool writable) {(void)n;(void)writable;assert(0);return false;}

/* The SCI2 volume comparison must already use the short, guarded RX path. */
void kui_sci2_transfer_begin(void) {assert(!s.transfer && s.port);s.transfer=true;}
void kui_sci2_transfer_end(void) {
    assert(s.transfer && !s.masked && !s.rx_locked);
    s.transfer=false;
}
bool kui_music_rx_begin(void) {
    assert(s.transfer && !s.rx_locked && !s.masked && s.job!=NETWORK && !media());
    s.rx_locked=true;
    return true;
}
void kui_music_rx_end(void) {
    assert(s.transfer && s.rx_locked && !s.masked);
    s.rx_locked=false;
}
uint32_t kui_test_irq_disable(void) {
    assert(s.transfer && !s.masked);s.masked=true;s.suspends=0;return 19;
}
void kui_test_g2_write(uintptr_t a,uint32_t value) {
    assert(s.masked && a==0xa05f781cu+32u*(s.suspends%3u) && value==(s.suspends<3));
    ++s.suspends;
}
uint32_t kui_test_g2_read(uintptr_t a) {assert(s.masked && a==0xa05f688cu);return 0x0e;}
void kui_test_irq_restore(uint32_t mask) {assert(mask==19 && s.masked && s.suspends==6);s.masked=false;}
static bool arm(void *ctx,uint8_t *buf,uint32_t n) {
    assert(ctx==s.port && buf && s.masked && s.suspends==3);
    assert(n==SCI2_CAPTURE_BYTES(media() && s.new_reads==1?1u:2u));
    ++s.arms;
    return true;
}
static enum sci2_result finish(void *ctx) {assert(s.masked && ctx==s.port);return SCI2_OK;}
bool sci2_sh4_open(struct sci2_sh4 *p,struct sci2_io *io) {
    assert(!s.port && !s.legacy && s.disconnects==1+s.restores && s.old_reads==2*s.disconnects);
    pinned();s.port=p;++s.opens;
    *io=(struct sci2_io){.ctx=p,.start=arm,.start_stream=arm,.finish=finish};
    return true;
}
bool sci2_sh4_close(struct sci2_sh4 *p) {
    assert(s.port==p && !s.masked && !s.transfer && (disk_status(0)&STA_NOINIT));
    ++s.closes;s.port=NULL;return s.fault!=UNSAFE_CLOSE && s.fault!=LIVE_TIMEOUT_UNSAFE;
}
const char *sci2_sh4_fault(const struct sci2_sh4 *p) {(void)p;return "simulated release fault";}
enum sci2_result sci2_card_init(struct sci2_card *c,const struct sci2_io *io) {
    c->io=*io;c->ready=true;c->blocks=BLOCKS;c->block_addressed=true;return SCI2_OK;
}
int kui_vmu_sd_identity_read(struct kui_loader_sd *sd,struct kui_vmu_sd_identity *id) {
    assert(sd->ready && sd->blocks==BLOCKS && sd->high_capacity && s.port);
    if(s.identities++ && s.opens==1) assert(s.new_reads==2 && s.transfer);
    else if(s.opens==2) assert(s.new_reads==2 && s.job==BENCH);
    else assert(!s.new_reads);
    *id=card;
    if(s.fault==WRONG_CID) id->cid[7]^=1;
    if(s.fault==LIVE_CID && s.identities>1) id->cid[15]^=1;
    return KUI_VMU_BACKING_OK;
}
bool sci2_prepare(struct sci2_reader *r,uint8_t *slots,size_t size,uint32_t blocks) {
    assert(blocks==(s.job==NETWORK || media()?2u:15u) && size>=SCI2_SLOT_BYTES(blocks) && !((uintptr_t)slots&31u));
    r->slots=slots;r->burst_blocks=blocks;return true;
}
enum sci2_result sci2_read(struct sci2_reader *r,struct sci2_card *c,uint32_t lba,uint32_t n,void *out) {
    (void)r;(void)c;(void)lba;(void)n;(void)out;assert(0);return SCI2_IO;
}
enum sci2_result sci2_read_stream(struct sci2_reader *r,struct sci2_card *c,uint32_t lba,uint32_t n,void *out) {
    assert(s.transfer && !s.legacy && s.port && c->ready);
    assert(s.rx_locked==(s.job!=NETWORK && !media()));
    ++s.new_reads;
    /* A read-only open selects its partition within the SCI2 session.
     * Installing the guard afterwards would miss the first sector. */
    if(media() && s.new_reads==1) {
        assert(!lba && n==1);
        assert(c->io.start_stream(c->io.ctx,r->slots,SCI2_CAPTURE_BYTES(1)));
        assert(c->io.finish(c->io.ctx)==SCI2_OK && !s.masked && s.arms==1);
    }
    if(s.new_reads==3 && (s.fault==LIVE_TIMEOUT || s.fault==LIVE_TIMEOUT_UNSAFE)) {
        assert(lba==start()+123 && n==1);
        c->ready=false;
        return SCI2_TIMEOUT;
    }
    if(n==sectors()) {
        if(s.job==NETWORK || media()) {
            assert(c->io.start_stream(c->io.ctx,r->slots,SCI2_CAPTURE_BYTES(2)));
            assert(c->io.finish(c->io.ctx)==SCI2_OK && !s.masked);
        } else assert(c->io.start_stream==arm && c->io.finish==finish);
        if(s.fault==NEW_POISON) return SCI2_POISONED;
        if(s.fault==NEW_READ || (s.fault==RESULT_READ && s.opens==2)) return SCI2_CRC;
    }
    read_sample(lba,n,out,true);
    return SCI2_OK;
}
bool sci2_sh4_tx_frame(void *ctx,const uint8_t *wire) {(void)ctx;(void)wire;return true;}
bool sci2_sh4_tx_prepare(void *ctx,const uint8_t *wire) {(void)ctx;(void)wire;return true;}
enum sci2_result sci2_sh4_tx_finish(void *ctx) {(void)ctx;return SCI2_OK;}
enum sci2_result sci2_sh4_tx_poll(void *ctx,uint32_t n,uint32_t *busy) {
    (void)ctx;(void)n;(void)busy;return SCI2_OK;
}
enum sci2_result sci2_write(struct sci2_writer *w,struct sci2_card *c,uint32_t lba,uint32_t n,const void *src) {
    assert(!s.rx_locked && s.transfer && s.port->isolated_tx && w->pipeline && c->ready && src);
    assert(n==1 && lba==start()+123 && (!s.unmounts || (s.job==BENCH && s.opens==2)));
    assert(w->preview_wait==s.preview && !w->late_ready);
    ++s.writes;
    if(s.fault==WRITE_TIMEOUT) return SCI2_TIMEOUT;
    if(s.preview && s.fault==PREVIEW_TIMEOUT) {
        s.us+=2025000;
        s.port->fault="TX poll timeout";
        s.port->poisoned=true;
        return SCI2_POISONED;
    }
    w->late_ready=s.late;
    return SCI2_OK;
}
enum sci2_result sci2_sync(struct sci2_card *c) {
    assert(s.transfer && s.port && c->ready);
    ++s.syncs;return s.fault==SYNC_FAILED || (s.syncs==2 && s.fault==RESULT_SYNC)?SCI2_IO:SCI2_OK;
}

static void scenario(enum fault f) {
    memset(&s,0,sizeof(s));
    s.fault=f;s.selected=f==OTHER?KUI_STORAGE_SCIF:KUI_STORAGE_SCI;
    s.requested=KUI_STORAGE_AUTO;s.cancel=f==CANCEL_EARLY;
    kui_sci2_reset_failure();
    connected();
    bool opened=kui_sci2_ftp_open();
    bool ordinary=f==OK || f==SUPERFLOPPY || f==PREVIEW;
    assert(opened==(ordinary || f>=SYNC_FAILED));
    assert(!s.legacy && s.disconnects>=1);
    if(opened) {
        pinned();
        assert(kui_sci2_active() && kui_sci2_storage_blocked() && !kui_sci2_legacy_open(0));
        assert(s.arms==1 && s.new_reads==2 && !s.writes && !s.syncs);
        uint8_t block[512]={0};
        bool timeout=f==LIVE_TIMEOUT || f==LIVE_TIMEOUT_UNSAFE;
        if(timeout) {
            uint64_t before=kui_media_mutation_epoch();
            assert(disk_read(0,block,123,1)==RES_ERROR);
            assert(kui_media_mutation_epoch()==before+1 && (disk_status(0)&STA_NOINIT));
            assert(!strcmp(kui_sci2_failure(),"SCI2 read / timeout"));
        } else if(f==PREVIEW) {
            for(unsigned i=0;i<3;++i) {
                s.preview=true;s.late=i==1;
                assert(!kui_sci2_preview_wait(true));
                assert(disk_write(0,block,123,1)==RES_OK);
                assert(kui_sci2_preview_wait(false)==s.late);
                s.preview=s.late=false;
                assert(disk_write(0,block,123,1)==RES_OK);
                assert(!kui_sci2_preview_wait(false));
            }
            assert(s.writes==6);
        } else if(f==PREVIEW_TIMEOUT) {
            for(unsigned i=0;i<3361;++i) assert(disk_write(0,block,123,1)==RES_OK);
            s.preview=true;
            assert(!kui_sci2_preview_wait(true));
            assert(disk_write(0,block,123,1)==RES_ERROR);
            assert(!kui_sci2_preview_wait(false));
            assert(!strcmp(kui_sci2_failure(),"TX poll timeout w=3361 2025ms"));
            assert(kui_sci2_quarantined() && (disk_status(0)&STA_NOINIT));
            assert(disk_write(0,block,123,1)!=RES_OK && s.writes==3362);
        } else assert(disk_write(0,block,123,1)==RES_OK && s.writes==1);
        assert(kui_sci2_capture_close()==ordinary);
        assert(s.unmounts==1 && s.syncs==(unsigned)(!timeout && f!=PREVIEW_TIMEOUT));
        if(timeout) assert(!s.writes && !strcmp(kui_sci2_failure(),"SCI2 read / timeout"));
        if(f==PREVIEW_TIMEOUT) assert(s.writes==3362 && !strcmp(kui_sci2_failure(),"TX poll timeout w=3361 2025ms"));
    } else assert(!s.unmounts && !s.writes);
    assert(s.disconnects==1u+(s.restores && f!=RESTORE_FAILED));
    assert(!s.legacy && !s.port && !s.masked && !s.transfer && !kui_sci2_active());
    assert(!kui_sci2_expected_card() && s.opens==s.closes && s.requested==KUI_STORAGE_AUTO);
    assert(disk_status(0)&STA_NOINIT);
    if(f==WRONG_CID) assert(s.opens==1 && !s.new_reads);
    if(f==WRONG_START || f==WRONG_COUNT) assert(s.new_reads==1);
    if(f==WRONG_BYTES || f==CANCEL_NEW) assert(s.arms==1);
    if(f==CANCEL_EARLY || f==CANCEL_OLD || f==OLD_READ) assert(!s.opens);
    bool poisoned=f==NEW_POISON || f==UNSAFE_CLOSE || f==LIVE_TIMEOUT_UNSAFE || f==PREVIEW_TIMEOUT;
    bool blocked=poisoned || f==OLD_RELEASE || f==INVALID_ID || f==UNMOUNT ||
                 f==RESTORE_CID || f==RESTORE_FAILED;
    assert(kui_sci2_quarantined()==poisoned && kui_sci2_storage_blocked()==blocked);
    assert(s.restores==(f!=OTHER && f!=PENDING && f!=INVALID_ID && f!=OLD_RELEASE &&
                        !poisoned && f!=UNMOUNT));
    if(ordinary || s.cancel) assert(!*kui_sci2_failure());
    if(blocked) {
        char reason[64];snprintf(reason,sizeof(reason),"%s",kui_sci2_failure());
        assert(reason[0]);kui_sci2_reset_failure();
        assert(!strcmp(reason,kui_sci2_failure()) && !kui_sci2_legacy_open(0));
        assert(!kui_sci2_ftp_session(BLOCKS));
    }
}

/* Use the public worker API, including close after a refused open. Never
 * persist a benchmark pass on an unverified card or after a failed sync. */
static void local(enum job job,enum fault f) {
    memset(&s,0,sizeof(s));
    s.job=job;s.fault=f;s.cancel=job==REPORT || f==CANCEL_EARLY;
    s.selected=f==IDE?KUI_STORAGE_IDE:f==OTHER || f==CROSS_SCI?KUI_STORAGE_SCIF:KUI_STORAGE_SCI;
    s.requested=KUI_STORAGE_AUTO;
    bool writable=job!=BROWSE && job!=MEDIA_READ;
    bool original=f==OTHER || f==CROSS_DEVICE || f==CROSS_SCI || f==IDE ||
        f==PENDING || f==DRIVE_AUDIO || f==DRIVE_RESET;
    bool success=f==OK || f==SUPERFLOPPY || (!writable && s.cancel);
    bool live_timeout=f==LIVE_TIMEOUT || f==LIVE_TIMEOUT_UNSAFE;
    bool late=live_timeout || f>=RESULT_SWAP || f==LIVE_CID || f==WRITE_TIMEOUT || f==UNMOUNT || f==SYNC_FAILED ||
        f==UNSAFE_CLOSE || f==RESTORE_CID || f==RESTORE_FAILED;
    bool blocked=f==INVALID_ID || f==RESULT_SWAP || f==LIVE_CID || f==OLD_RELEASE || f==NEW_POISON || f==UNMOUNT ||
        f==UNSAFE_CLOSE || f==LIVE_TIMEOUT_UNSAFE || f==RESTORE_CID || f==RESTORE_FAILED;
    struct kui_storage_session active={0}, nested={0};
    const char *error=job==BENCH?kui_storage_session_open_benchmark(&active):
                      job==REPORT?kui_storage_session_open_report(&active):
                      media()?kui_storage_session_open_media(&active,writable):
                              kui_storage_session_open(&active,writable);
    assert((error==NULL)==(original || success || late));
    if(!error) {
        assert(active.connected && active.sci2==!original);
        assert(!s.pauses || job==BENCH);
        assert(kui_storage_session_open(&nested,writable));
        assert(!kui_storage_session_close(&nested) && !s.unmounts);
        if(original) {
            assert(s.legacy && !s.opens && !s.disconnects && !s.pauses);
        } else {
            assert(!s.legacy && s.port && s.opens==1 && s.new_reads==2 && s.old_reads==2);
            assert(s.arms==(media()?2u:0u) && !s.writes && !s.syncs);
            pinned();
            uint8_t block[512]={0};
            assert(disk_initialize(0)==(writable?0:STA_PROTECT));
            struct kui_storage_errors errors;
            kui_sci2_storage_errors(&errors);
            assert(!errors.total);
            struct kui_vmu_sd_identity live={0};
            assert(!kui_sci2_card_identity(NULL) && s.identities==1);
            assert(kui_sci2_card_identity(&live)==(f!=LIVE_CID) && s.identities==2);
            if(f!=LIVE_CID) {
                assert(live.sectors==card.sectors && live.high_capacity==card.high_capacity);
                assert(!memcmp(live.cid,card.cid,sizeof(card.cid)));
            }
            if(f==LIVE_CID) {
                assert(!live.sectors && !kui_sci2_card_identity(&live) && s.identities==2);
                assert(disk_read(0,block,123,1)==RES_ERROR && s.new_reads==2);
                assert(disk_write(0,block,123,1)!=RES_OK && !s.writes);
            } else if(live_timeout) {
                assert(disk_read(0,block,123,1)==RES_ERROR && (disk_status(0)&STA_NOINIT));
                assert(disk_read(0,block,123,1)!=RES_OK && s.new_reads==3);
            } else if(!writable) {
                assert(disk_write(0,block,123,1)==RES_WRPRT && !s.writes);
                assert(disk_initialize(0)==STA_PROTECT);
            } else if(f==WRITE_TIMEOUT) {
                assert(disk_write(0,block,123,1)==RES_ERROR);
                assert(disk_write(0,block,123,1)!=RES_OK && s.writes==1);
            } else assert(disk_write(0,block,123,1)==RES_OK && s.writes==1);
            if(live_timeout || f==WRITE_TIMEOUT) {
                kui_sci2_storage_errors(&errors);
                assert(errors.total==1 && errors.timeout_errors==1 && !errors.io_errors &&
                       !errors.crc_errors && !errors.sync_errors && !errors.init_errors &&
                       !errors.rejected_errors && errors.last_result==KUI_STORAGE_ERROR_TIMEOUT);
                assert(errors.read_errors==live_timeout && errors.write_errors==!live_timeout);
                assert(errors.last_operation==(live_timeout?KUI_STORAGE_ERROR_READ:KUI_STORAGE_ERROR_WRITE));
                assert(errors.last_transport==KUI_STORAGE_SCI && errors.last_count==1 &&
                       errors.last_lba==start()+123);
            }
        }
        if(job==BENCH) {
            if(f==SUPERFLOPPY) s.cancel=true;
            error=kui_storage_session_finish_test(&active);
            bool saving=success || f==RESULT_SYNC;
            assert((error==NULL)==(saving || original));
            assert(active.sci2==saving && !!s.port==saving && s.legacy==original);
            if(saving) {
                uint8_t record[512]={0};
                assert(s.restores==1 && s.disconnects==2 && s.syncs==1 && s.opens==2);
                assert(s.old_reads==4 && s.new_reads==4 && s.legacy_ids==3);
                assert(disk_write(0,record,123,1)==RES_OK && s.writes==2);
                if(f==SUPERFLOPPY) assert(s.cancel);
            }
            if(f==RESULT_SWAP || f==RESULT_READ) assert(s.writes==1);
            if(!error) assert(kui_storage_session_open(&nested,false));
        }
    }
    if(job==REPORT) assert(s.cancel);
    const char *closed=kui_storage_session_close(&active);
    assert((closed!=NULL)==((late && job!=BENCH) || f==RESULT_SYNC));
    assert(!kui_storage_session_close(&active));
    assert(!kui_sci2_expected_card() && s.opens==s.closes && s.requested==KUI_STORAGE_AUTO);
    assert(!s.port && !s.legacy && !s.transfer && !s.masked && !kui_sci2_active());
    assert(!writable?(!s.writes && !s.syncs):s.writes<=(job==BENCH?2u:1u));
    bool quiet=job==BENCH && !original && f!=EJECTED && f!=SUPERFLOPPY;
    assert(s.connects==1+s.restores && s.pauses==(quiet || blocked));
    assert(s.resumes==(s.pauses && !blocked));
    assert(kui_sci2_storage_blocked()==blocked);
    if(blocked) {
        unsigned connects=s.connects;
        assert(kui_storage_session_open(&active,true) && s.connects==connects);
    }
}

int main(void) {
    /* Unsafe release stays latched until a reset. Isolate each case. */
    unsigned cases=0;
    for(enum job job=NETWORK;job<=REPORT;++job) {
        for(enum fault f=OK;f<END;++f) {
            if(job==NETWORK && f>PREVIEW_TIMEOUT) continue;
            if(f>=RESULT_SWAP && job!=BENCH) continue;
            if(job==REPORT && (f==CANCEL_EARLY || f==CANCEL_NEW || f==CANCEL_OLD)) continue;
            if(job!=NETWORK && (f==PREVIEW || f==PREVIEW_TIMEOUT)) continue;
            if((job==BROWSE || job==MEDIA_READ) && (f==WRITE_TIMEOUT || f==SYNC_FAILED)) continue;
            pid_t child=fork();
            assert(child>=0);
            if(!child) {
                if(job==NETWORK) scenario(f);
                else local(job,f);
                if(!kui_sci2_storage_blocked()) {
                    if(job==NETWORK) scenario(OK);
                    else local(job,OK);
                }
                _exit(0);
            }
            int status;
            assert(waitpid(child,&status,0)==child);
            if(!WIFEXITED(status) || WEXITSTATUS(status)) {
                fprintf(stderr,"SCI2 gate job %d scenario %d failed\n",job,f);
                return 1;
            }
            ++cases;
        }
    }
    printf("PASS SCI2 gate: %u cases covering network, browsing, edits, benchmarks, live identity, audio and quarantine\n",cases);
    return 0;
}
