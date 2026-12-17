/* SPDX-License-Identifier: GPL-3.0-only */
/* Real storage sessions, gate, SCI2 adapter, diskio and FatFs. A new process
 * isolates each power-off latch. No reset hook is required in the driver. */
#define _POSIX_C_SOURCE 200809L
#include "platform.h"
#include "storage_session.h"
#include "sci2_gate.h"
#include "sci_audit.h"
#include "sci_sd_bus.h"
#include "sd_reader.h"
#include "reader.h"
#include "writer.h"
#include "sh4.h"
#include "kui/cd_audio.h"
#include "kui/media.h"
#include "kui/music.h"
#include "kui/storage_error.h"
#include "kui/vmu_backing.h"
#include "diskio.h"
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum job { BROWSE, EDIT, MEDIA_READ, MEDIA_WRITE, REPORT, BENCH,
           CARD_CHECK, CHECK_UI, BOUNDED_PASS, VERIFY_PASS, WRITE_PASS, REPORT_PASS, SCAN_RETRY };
enum fault {
    OK, STOP_HELD, STOP_FIRST, STOP_SECOND, STOP_PROMOTE, AUDIO, RESET, PENDING, BUSY, REFUSED,
    SCIF, IDE, NO_RAM, NO_CARD, NO_ID, BAD_FS, TOO_SHORT, BAD_SAMPLE, SAMPLE_CRC, SAMPLE_CLOSE,
    SAMPLE_SWAP,
    REOPEN_FAIL, CAPACITY, ADDRESS, SWAP, PARTITION, LAST_BYTE, STREAM_CRC, PROMOTE,
    LIVE_SWAP, LIVE_READ, LIVE_WRITE, FIRST_WRITE, VMU_WRITE, SYNC, SYNC_SWAP, UNMOUNT, RELEASE, PENDING_CLOSE, PENDING_RELEASE,
    HISTORY_SWAP, HISTORY_READ, HISTORY_SYNC, END,
    MOVED, CLOSED, RETRY_LOOKUP, RETRY_CRC, RETRY_WRITE, RETRY_STALE, RETRY_OTHER, RETRY_NO_ERROR,
    RETRY_DUPLICATE, RETRY_CHANGED, RETRY_FAULT, RETRY_UNSAFE, RETRY_READONLY,
    VERIFY_RECOVER, VERIFY_TWICE, VERIFY_SWAP_BEFORE, VERIFY_SWAP_AFTER, VERIFY_REPLAY_TIMEOUT,
    VERIFY_REPLAY_CRC, VERIFY_REPLAY_POISON, VERIFY_STOP, VERIFY_PENDING, VERIFY_UNREADY,
    VERIFY_ID_STOP, VERIFY_ID_PENDING, VERIFY_REPLAY_FAULT, VERIFY_RESET, VERIFY_AUDIO, VERIFY_NO_READY,
    VERIFY_SINGLE, VERIFY_TOO_LARGE, VERIFY_CRC, VERIFY_DMA, VERIFY_SELECTED, VERIFY_ACTIVE,
    VERIFY_CARD_ACTIVE, VERIFY_CARD_POISON, VERIFY_PORT_POISON, VERIFY_DISABLED, VERIFY_ORDINARY
};
enum { VOLUME=96u*1024u*1024u/512u, OFFSET=32u, SCRATCH=VOLUME-1u };
static int image;
static bool exfat;
static struct {
    enum job job, next;
    enum fault fault;
    unsigned start, opens, closes, phase, ids, bounded, stream, syncs, writes, pauses, resumes;
    struct sci2_sh4 *port;
    bool stop, alt, transfer, rx, mounted, caller, writing, dismount, busy, explicit_sci;
    struct kui_storage_errors error;
    uint8_t scratch[512];
} s;
static bool writable(void) {
    return s.job==EDIT || s.job==MEDIA_WRITE || s.job==REPORT || s.job==BENCH ||
        s.job==WRITE_PASS || s.job==REPORT_PASS || s.job==SCAN_RETRY;
}
static bool guarded(void) {
    return s.job==MEDIA_READ || s.job==MEDIA_WRITE || s.job==REPORT ||
        s.job==SCAN_RETRY || s.job==REPORT_PASS || s.job==CARD_CHECK || s.job==CHECK_UI;
}
static bool alternate(void) {return s.fault==SCIF || s.fault==IDE;}
static unsigned sectors(void) {return writable() || s.job>=CARD_CHECK?64u:8u;}

void *__real_aligned_alloc(size_t align,size_t bytes);
void *__wrap_aligned_alloc(size_t align,size_t bytes) {
    return s.fault==NO_RAM?NULL:__real_aligned_alloc(align,bytes);
}
void kui_log(const char *format,...) {(void)format;}
bool kui_cancelled(void) {return s.stop;}
bool kui_cd_audio_owns_drive(void) {return s.fault==AUDIO || s.fault==VERIFY_AUDIO;}
bool kui_disc_reset_required(void) {return s.fault==RESET;}
bool kui_disc_read_pending(void *p) {assert(!p);return s.fault==PENDING || s.busy;}
void kui_music_status_copy(struct kui_music_status *out) {
    *out=(struct kui_music_status){.playing=s.pauses==s.resumes};
}
void kui_music_pause(void) {assert(!s.port);++s.pauses;}
void kui_music_resume(void) {assert(!s.port && !kui_sci2_storage_blocked());++s.resumes;}
uint64_t timer_us_gettime64(void) {static uint64_t now;return now+=10;}
uint32_t kui_clock_fattime(void) {return 0;}

/* Fail even a single fallback to the legacy SD implementation. */
bool kui_sd_connect(void) {assert(0);return false;}
bool kui_sd_card_identity(struct kui_vmu_sd_identity *out) {(void)out;assert(0);return false;}
void kui_sd_disconnect(void) {assert(s.alt && !s.port);s.alt=false;}
void kui_sd_set_params(unsigned link,bool crc) {
    assert(crc && (link==KUI_STORAGE_AUTO ||
           (link==KUI_STORAGE_SCI && (s.job==CARD_CHECK || s.job==CHECK_UI))));
    s.explicit_sci=link==KUI_STORAGE_SCI;
}
unsigned kui_storage_selected(void) {
    return s.fault==SCIF?KUI_STORAGE_SCIF:s.fault==IDE?KUI_STORAGE_IDE:KUI_STORAGE_SCI;
}
unsigned kui_storage_active(void) {return kui_storage_selected();}
bool kui_sci_sd_faulted(void) {return false;}
const char *kui_sci_sd_release_problem(void) {return "";}
bool kui_sci_audit_idle(void) {return !s.alt && s.fault!=BUSY;}
enum kui_sci_route kui_sci_native_route(void) {
    assert(!s.port && !s.alt);
    if(!kui_sci_audit_idle() || s.fault==REFUSED) return KUI_SCI_ROUTE_REFUSED;
    if(alternate()) {s.alt=true;return KUI_SCI_ROUTE_CONNECTED;}
    return KUI_SCI_ROUTE_NATIVE;
}
void kui_sci_native_detected(void) {assert(!s.alt);}
void kui_sci_native_select(void) {assert(!s.alt);}
bool kui_sci_native_try_ide(void) {return false;}
void kui_sci_native_error(const struct kui_storage_errors *e) {
    assert(e->total==1 && e->last_transport==KUI_STORAGE_SCI);
    s.error=*e;
}

FRESULT __real_f_mount(FATFS *,const TCHAR *,BYTE);
FRESULT __wrap_f_mount(FATFS *fs,const TCHAR *path,BYTE now) {
    assert((s.port || s.alt) && !strcmp(path,"0:"));
    if(fs && !s.caller) assert(disk_initialize(0)==STA_PROTECT);
    if(fs && s.job==CHECK_UI && s.stream) s.caller=true;
    s.mounted=fs!=NULL;
    FRESULT r=__real_f_mount(fs,path,now);
    if(!fs && s.dismount && (s.fault==PENDING_CLOSE || s.fault==PENDING_RELEASE)) s.busy=true;
    return !fs && s.caller && s.fault==UNMOUNT?FR_DISK_ERR:r;
}

/* Each open initializes the controller and reads a fresh ID. A successful
 * bounded read must be released before the independent streaming pass. */
bool sci2_sh4_open(struct sci2_sh4 *port,struct sci2_io *io) {
    assert(!s.alt && !s.port && !s.mounted && s.opens==s.closes);
    if(s.job==CARD_CHECK || s.job==CHECK_UI) assert(s.explicit_sci);
    if(s.opens && s.fault==REOPEN_FAIL) return false;
    if(s.next || (s.job==BENCH && s.opens==2)) {
        if(s.next) {s.job=s.next;s.next=0;}
        s.phase=s.opens;s.bounded=0;s.stream=0;
    }
    ++s.opens;s.port=port;s.ids=0;s.caller=false;
    *io=(struct sci2_io){.ctx=port};
    return true;
}
bool sci2_sh4_close(struct sci2_sh4 *port) {
    assert(port==s.port && !s.mounted && !s.transfer && (disk_status(0)&STA_NOINIT));
    s.port=NULL;
    ++s.closes;
    return !(s.fault==SAMPLE_CLOSE && s.closes==1) &&
        !(s.caller && (s.fault==RELEASE || s.fault==PENDING_RELEASE));
}
const char *sci2_sh4_fault(const struct sci2_sh4 *port) {(void)port;return "hardware";}
enum sci2_result sci2_card_init(struct sci2_card *card,const struct sci2_io *io) {
    if(s.fault==NO_CARD) return SCI2_CARD;
    card->io=*io;card->ready=true;card->block_addressed=exfat;
    card->blocks=VOLUME+s.start-(s.fault==TOO_SHORT && !s.start);
    if(s.opens>=2 && s.fault==CAPACITY) ++card->blocks;
    if(s.opens>=2 && s.fault==ADDRESS) card->block_addressed=!exfat;
    return SCI2_OK;
}
#if KUI_SCI2_SPECIAL_GUI
static void verify_cid(struct kui_vmu_sd_identity *id);
static enum sci2_result verify_fetch(bool stream,struct sci2_reader *r,struct sci2_card *c,
                                     uint32_t lba,uint32_t count,uint8_t *out);
#endif
int kui_vmu_sd_identity_read(struct kui_loader_sd *sd,struct kui_vmu_sd_identity *id) {
    assert(s.port && sd->ready && !s.busy);
    ++s.ids;
    *id=(struct kui_vmu_sd_identity){.sectors=sd->blocks,.high_capacity=sd->high_capacity,.cid={42,7}};
#if KUI_SCI2_SPECIAL_GUI
    if(s.fault>=VERIFY_RECOVER) verify_cid(id);
#endif
    if(s.port->isolated_tx && s.fault==STOP_PROMOTE) s.stop=true;
    if((s.opens==1 && s.ids>1 && s.fault==SAMPLE_SWAP) || (s.writes && s.fault==VMU_WRITE) ||
       (s.opens==2 && s.fault==SWAP) || (s.caller && s.fault==LIVE_SWAP) ||
       (s.opens>=3 && s.fault==HISTORY_SWAP) || (s.writing && s.fault==FIRST_WRITE) ||
       (s.syncs && s.fault==SYNC_SWAP)) id->cid[15]^=1;
    return s.fault==NO_ID?KUI_VMU_BACKING_IDENTITY:KUI_VMU_BACKING_OK;
}
void kui_sci2_transfer_begin(void) {assert(s.port && !s.transfer && !s.busy);s.transfer=true;}
void kui_sci2_transfer_end(void) {assert(s.port && s.transfer && !s.rx);s.transfer=false;}
bool kui_music_rx_begin(void) {assert(s.transfer && !s.rx);s.rx=true;return true;}
void kui_music_rx_end(void) {assert(s.transfer && s.rx);s.rx=false;}
uint32_t kui_test_irq_disable(void) {assert(0);return 0;}
void kui_test_irq_restore(uint32_t mask) {(void)mask;assert(0);}
uint32_t kui_test_g2_read(uintptr_t a) {(void)a;assert(0);return 0;}
void kui_test_g2_write(uintptr_t a,uint32_t v) {(void)a;(void)v;assert(0);}
bool sci2_prepare(struct sci2_reader *r,uint8_t *slots,size_t bytes,uint32_t burst) {
    assert((burst==2 || burst==15) && bytes>=SCI2_SLOT_BYTES(burst));
    r->slots=slots;r->burst_blocks=burst;return true;
}
static void le32(uint8_t *p,uint32_t n) {
    for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(n>>(i*8));
}
static enum sci2_result fetch(bool stream,struct sci2_reader *r,struct sci2_card *c,
                              uint32_t lba,uint32_t count,uint8_t *out) {
    assert(s.port && s.transfer && c->ready && s.ids);
    assert(s.rx==(r->burst_blocks==15));
#if KUI_SCI2_SPECIAL_GUI
    if(s.fault>=VERIFY_RECOVER) return verify_fetch(stream,r,c,lba,count,out);
#endif
    if(!stream || guarded() || s.job==BROWSE) assert(r->burst_blocks==2);
    if(stream && (s.job==WRITE_PASS || s.job==VERIFY_PASS)) assert(r->burst_blocks==15);
    if(s.job==BOUNDED_PASS) assert(!stream);
    if(s.caller && s.job>=VERIFY_PASS) assert(stream);
    assert(kui_block_range(lba,count,c->blocks));
    /* A different valid MBR extent can have the same CID and identical
     * filesystem bytes. Preserve physical capacity while shifting the view. */
    uint32_t start=s.start-(s.phase && s.fault==MOVED);
    if(!lba && start) {
        assert(count==1);
        memset(out,0,512);
        out[510]=0x55;out[511]=0xaa;out[446+4]=exfat?0x07:0x0c;
        le32(out+446+8,start);
        le32(out+446+12,VOLUME-(s.fault==TOO_SHORT || (s.fault==PARTITION && stream) ||
                                  (s.fault==PROMOTE && s.port->isolated_tx)));
        return SCI2_OK;
    }
    assert(lba>=start);
    if(lba==start+SCRATCH) {
        assert(s.caller && count==1);
        memcpy(out,s.scratch,512);
        if(s.fault==RETRY_CRC) return SCI2_CRC;
        if(s.fault==RETRY_FAULT) return SCI2_POISONED;
        if(s.fault==RETRY_UNSAFE) s.port->fault="DMA short";
        return s.fault==LIVE_READ || s.fault==RETRY_UNSAFE?SCI2_TIMEOUT:SCI2_OK;
    }
    size_t bytes=count*512u;
    assert(pread(image,out,bytes,(off_t)(lba-start)*512)==(ssize_t)bytes);
    if(s.fault==BAD_FS && lba==s.start) memset(out,0,512);
    if(count>1) {
        assert(!s.caller && lba==start && count==sectors() && !((uintptr_t)out&31u));
        if(stream) {
            assert(s.opens==2u+s.phase && s.bounded==s.stream+1u);
            ++s.stream;
            if(s.fault==STOP_SECOND) s.stop=true;
            if(s.fault==LAST_BYTE) out[bytes-1]^=1;
            if(s.fault==STREAM_CRC || (s.phase && s.fault==HISTORY_READ)) return SCI2_CRC;
        } else {
            assert(s.opens==1u+s.phase && s.bounded==s.stream);
            ++s.bounded;
            if(s.fault==STOP_FIRST) s.stop=true;
            if(s.fault==BAD_SAMPLE) return SCI2_SHORT;
            if(s.fault==SAMPLE_CRC) return SCI2_CRC;
        }
    }
    return SCI2_OK;
}
enum sci2_result sci2_read(struct sci2_reader *r,struct sci2_card *c,uint32_t lba,uint32_t n,void *p) {
    return fetch(false,r,c,lba,n,p);
}
enum sci2_result sci2_read_stream(struct sci2_reader *r,struct sci2_card *c,uint32_t lba,uint32_t n,void *p) {
    return fetch(true,r,c,lba,n,p);
}
enum sci2_result sci2_write(struct sci2_writer *w,struct sci2_card *c,uint32_t lba,uint32_t n,const void *src) {
    assert(s.caller && writable() && s.transfer && c->ready && w->pipeline && s.port->isolated_tx);
    assert(s.stream==s.bounded && s.stream && n==1 && lba==s.start+SCRATCH);
    ++s.writes;
    memcpy(s.scratch,src,512); /* Even a timed-out write can reach the card. */
    return s.fault==LIVE_WRITE?SCI2_TIMEOUT:SCI2_OK;
}
enum sci2_result sci2_sync(struct sci2_card *card) {
    assert(s.transfer && s.port && card->ready && writable());
    ++s.syncs;
    return s.fault==SYNC || (s.phase && s.fault==HISTORY_SYNC)?SCI2_IO:SCI2_OK;
}
bool sci2_sh4_tx_frame(void *ctx,const uint8_t *wire) {(void)ctx;(void)wire;assert(0);return false;}
bool sci2_sh4_tx_prepare(void *ctx,const uint8_t *wire) {(void)ctx;(void)wire;assert(0);return false;}
enum sci2_result sci2_sh4_tx_finish(void *ctx) {(void)ctx;assert(0);return SCI2_IO;}
enum sci2_result sci2_sh4_tx_poll(void *ctx,uint32_t limit,uint32_t *busy) {
    (void)ctx;(void)limit;(void)busy;assert(0);return SCI2_IO;
}

static void exercise(FATFS *fs) {
    bool bounded=s.job==BOUNDED_PASS;
    assert(s.port && s.ids>=2 && s.opens==2u+s.phase-bounded);
    assert(s.bounded==1u && s.stream==s.bounded-bounded);
    assert(!s.mounted && !kui_media_read_cache_active());
    s.caller=true;
    uint8_t buf[512]={0xcd};
    for(int pass=0;pass<2;pass++) {
        if(pass) assert(f_mount(NULL,"0:",0)==FR_OK);
        assert(f_mount(fs,"0:",1)==FR_OK);
        assert(disk_initialize(0)==(writable()?0:STA_PROTECT));
        if(!writable()) assert(disk_write(0,buf,SCRATCH,1)==RES_WRPRT);
        if(s.fault==UNMOUNT) break;
    }
    if(s.fault==LIVE_SWAP) return; /* The close-time ID check must catch it. */
    struct kui_vmu_sd_identity id;
    assert(kui_storage_session_identity(&id) && id.cid[0]==42 && id.sectors==VOLUME+s.start);
    if(s.fault==LIVE_READ) {
        assert(disk_read(0,buf,SCRATCH,1)==RES_ERROR && s.error.read_errors==1);
        assert(disk_read(0,buf,SCRATCH,1)!=RES_OK);
    } else if(s.fault==FIRST_WRITE) {
        s.writing=true;
        assert(disk_write(0,buf,SCRATCH,1)==RES_ERROR && !s.writes);
    } else if(s.fault==VMU_WRITE) {
        kui_sci2_guard_vmu_writes();
        assert(disk_write(0,buf,SCRATCH,1)==RES_OK && s.writes==1);
        /* Keep the same capacity and addressing mode but change the CID
         * between a save payload and the following directory write. */
        buf[0]=0x44;
        assert(disk_write(0,buf,SCRATCH,1)==RES_ERROR);
        assert(s.writes==1 && s.scratch[0]==0xcd);
    } else if(s.fault==LIVE_WRITE) {
        assert(disk_write(0,buf,SCRATCH,1)==RES_ERROR && s.error.write_errors==1);
        assert(disk_write(0,buf,SCRATCH,1)!=RES_OK && s.writes==1);
    } else if(writable()) {
        assert(disk_write(0,buf,SCRATCH,1)==RES_OK);
        memset(buf,0,sizeof(buf));
        assert(disk_read(0,buf,SCRATCH,1)==RES_OK && buf[0]==0xcd);
    }
}

static void scenario(enum job job,enum fault f,unsigned offset) {
    FATFS fs;
    s.job=job;s.fault=f;s.start=offset;s.stop=f==STOP_HELD;
    struct kui_storage_session card={0},nested={0};
    const char *e=job==BENCH?kui_storage_session_open_benchmark(&card):
        job==REPORT?kui_storage_session_open_report(&card):
        guarded()?kui_storage_session_open_media(&card,writable()):kui_storage_session_open(&card,writable());
    bool late=f>=LIVE_SWAP;
    bool ok=f==OK || alternate() || (f==STOP_HELD && (job==REPORT || !writable()));
    assert((!e)==(ok || late));
    if(!e) {
        assert(card.connected && card.sci2==!alternate() && kui_storage_session_owned());
        assert(kui_storage_session_open(&nested,true));
        assert(!kui_storage_session_close(&nested) && kui_storage_session_owned());
        assert(!s.writes && !s.syncs);
        if(alternate()) assert(s.alt && !s.opens);
        else {
            assert(s.pauses==(job==BENCH));
            exercise(&fs);
            s.dismount=true;
            if(job==BENCH) {
                s.stop=true; /* Even a stopped benchmark can publish its result. */
                e=kui_storage_session_finish_test(&card);
                bool save=f==OK || f==HISTORY_SYNC;
                assert((!e)==save && !!s.port==save);
                if(save) {
                    assert(s.syncs && s.writes==1 && s.stop);
                    exercise(&fs);
                    assert(s.writes==2);
                }
                if(f==HISTORY_SWAP || f==HISTORY_READ) assert(s.writes==1);
            }
        }
        if(!e) e=kui_storage_session_close(&card);
        assert((!e)==ok);
    }
    assert(!kui_storage_session_close(&card) && !kui_storage_session_owned());
    assert(!s.port && !s.alt && !s.transfer && !s.rx && !s.mounted && s.opens==s.closes);
    assert(!kui_sci2_active() && !kui_sci2_expected_card() && (disk_status(0)&STA_NOINIT));
    if(!writable() || (!ok && !late)) {
        assert(!s.writes);
        if(f!=STOP_PROMOTE) assert(!s.syncs);
    }
    if(f>=AUDIO && f<=NO_RAM) assert(!s.opens);
    if(f>=STOP_HELD && f<=STOP_PROMOTE) {
        assert(s.stop && !kui_sci2_storage_blocked());
        if(!ok) assert(kui_storage_session_stopped(e));
    }
    if(f==SYNC || f==HISTORY_SYNC) assert(s.error.sync_errors==1);
    if(f==PENDING_CLOSE || f==PENDING_RELEASE) {
        assert(s.busy && !s.syncs && kui_sci2_storage_blocked());
        if(f==PENDING_RELEASE) assert(kui_sci2_quarantined());
    }
    if(f==SAMPLE_CLOSE || f==SAMPLE_SWAP || f==SWAP || f==LAST_BYTE || f==PROMOTE ||
       f==LIVE_SWAP || f==LIVE_WRITE || f==VMU_WRITE ||
       f==SYNC || f==FIRST_WRITE || f==SYNC_SWAP || f==UNMOUNT || f==RELEASE ||
       f==HISTORY_SWAP || f==HISTORY_SYNC) {
        assert(kui_sci2_storage_blocked());
    }
    if(kui_sci2_storage_blocked()) {
        unsigned opens=s.opens;
        kui_sci2_reset_failure();
        assert(!ok && *kui_sci2_failure() && !s.resumes);
        assert(kui_storage_session_open_report(&card) && s.opens==opens);
    } else assert(s.pauses==s.resumes);
}

static bool run_case(const char *fmt,enum job job,enum fault f,unsigned layout,
                     void (*run)(enum job,enum fault,unsigned)) {
    pid_t pid=fork();assert(pid>=0);
    if(!pid) {run(job,f,layout?OFFSET:0);_exit(0);}
    int status;
    assert(waitpid(pid,&status,0)==pid);
    if(WIFEXITED(status) && !WEXITSTATUS(status)) return true;
    fprintf(stderr,"Failed job %u, fault %u on %s layout %u\n",job,f,fmt,layout);
    return false;
}

#if KUI_SCI2_SPECIAL_GUI
#include "sci2_special_cases.inc"
#include "sci2_verify_retry.inc"
#endif

int main(int argc,char **argv) {
    assert(argc==3 && (!strcmp(argv[1],"fat32") || !strcmp(argv[1],"exfat")));
    exfat=!strcmp(argv[1],"exfat");
    image=open(argv[2],O_RDONLY);
    assert(image>=0 && lseek(image,0,SEEK_END)==VOLUME*512u);
    unsigned cases=0;
    for(unsigned layout=0;layout<2;layout++) for(enum job job=BROWSE;job<=BENCH;job++)
        for(enum fault f=OK;f<END;f++) {
            if((f==PARTITION || f==PROMOTE) && !layout) continue;
            if(f>=HISTORY_SWAP && job!=BENCH) continue;
            if(((f>=LIVE_WRITE && f<=SYNC_SWAP) || f==PROMOTE || f==STOP_PROMOTE) &&
               (job==BROWSE || job==MEDIA_READ)) continue;
            if(job==REPORT && f>=STOP_FIRST && f<=STOP_PROMOTE) continue;
            if(f==VMU_WRITE && job!=MEDIA_WRITE && job!=EDIT) continue;
            if(!run_case(argv[1],job,f,layout,scenario)) return 1;
            ++cases;
        }
#if KUI_SCI2_SPECIAL_GUI
    if(!special_cases(argv[1]) || !verify_cases(argv[1])) return 1;
#endif
    assert(!close(image));
    printf("PASS native SCI2 storage on %s, %u cases, whole-volume and MBR, no legacy calls\n",argv[1],cases);
    return 0;
}
