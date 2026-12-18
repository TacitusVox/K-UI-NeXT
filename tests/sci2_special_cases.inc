/* SPDX-License-Identifier: GPL-3.0-only */
/* Additional 4D cases in the native harness. Keep each job in one child
 * process from selection through release, including failed handoffs. */
#include "sci2_check.h"
#include "sci2_fault.h"
#include "sci2_native.h"

static uint32_t expected_crc(void) {
    uint8_t sample[64*512];
    assert(pread(image,sample,sizeof(sample),0)==(ssize_t)sizeof(sample));
    return kui_crc32(0,sample,sizeof(sample));
}

static void check_card(enum job job,enum fault f) {
    s.job=job;s.fault=f;s.stop=f==STOP_HELD;
    if(job==CHECK_UI) {
        struct kui_sci2_check result;
        assert(kui_sci2_check_card(&result)==(f==OK));
        assert(result.passed==(f==OK) && result.message && *result.message);
        assert(result.halted==kui_sci2_storage_faulted());
        assert(result.stopped==(f==STOP_HELD || f==STOP_FIRST || f==STOP_SECOND));
        if(result.passed) {
            assert(!result.halted && result.exfat==exfat && result.partitioned==!!s.start);
            assert(result.start==s.start && result.count==VOLUME && result.sectors==VOLUME+s.start);
            assert(result.crc==expected_crc() && s.stream==1 && s.bounded==1);
        }
    } else {
        struct kui_storage_session card={0};
        uint32_t crc=0;
        const char *e=kui_storage_session_check(&card,&crc);
        assert((!e)==(f==OK));
        if(!e) {
            FATFS fs;
            assert(crc==expected_crc() && card.sci2);
            exercise(&fs); /* Still protected after two caller mounts. */
            assert(!kui_storage_session_close(&card));
        }
    }
    assert(!s.writes && !s.syncs && !s.explicit_sci);
    if(f==STOP_HELD || (f>=AUDIO && f<=NO_RAM)) assert(!s.opens);
}

static void refuse_foreign_owner(const struct kui_storage_session *card) {
    struct kui_storage_session stale=*card;
    struct kui_sci2_check r;
    uint32_t crc;
    assert(kui_storage_session_reopen(&stale,true));
    assert(kui_storage_session_reopen_bounded(&stale));
    assert(kui_storage_session_reopen_report(&stale));
    assert(kui_storage_session_retry_read(&stale,kui_media_mutation_epoch()));
    assert(kui_storage_session_check(&stale,&crc));
    assert(!kui_sci2_check_card(&r) && !r.halted);
    assert(kui_storage_session_owned() && s.mounted && s.port && s.opens==2 && s.closes==1);
}

/* Fail a real diskio operation. A successful write during the lookup, a
 * timed-out write, or even an extra failed read invalidates the retry. */
static uint64_t lookup(enum fault f) {
    uint8_t buf[512]={0x51};
    if(f==RETRY_LOOKUP) assert(disk_write(0,buf,SCRATCH,1)==RES_OK);
    uint64_t before=kui_media_mutation_epoch();
    if(f==RETRY_WRITE) {
        s.fault=LIVE_WRITE;
        assert(disk_write(0,buf,SCRATCH,1)==RES_ERROR && s.error.write_errors==1);
    } else if(f==RETRY_NO_ERROR) {
        assert(disk_read(0,buf,SCRATCH,1)==RES_OK);
    } else {
        if(f==RETRY_CHANGED) assert(disk_write(0,buf,SCRATCH,1)==RES_OK);
        s.fault=f==RETRY_CRC || f==RETRY_FAULT || f==RETRY_UNSAFE?f:LIVE_READ;
        assert(disk_read(0,buf,SCRATCH,1)==RES_ERROR && s.error.read_errors==1);
        if(s.fault==LIVE_READ) assert(s.error.timeout_errors==1);
        if(f==RETRY_DUPLICATE) assert(disk_read(0,buf,SCRATCH,1)!=RES_OK);
    }
    return f==RETRY_STALE?before-1:before;
}

/* Follow the mode changes of a real trial (selection, bounded, stream,
 * reserve, write, verify, cleanup, live writer), or finish a recovered
 * scan while Stop remains held. The same owner must survive every pass. */
static void continue_job(struct kui_storage_session *card,FATFS *fs) {
    if(s.job==SCAN_RETRY) {
        s.next=REPORT_PASS;s.stop=true;
        assert(f_mount(NULL,"0:",0)==FR_OK);
        assert(!kui_storage_session_reopen_report(card) && s.stop);
        exercise(fs);
        assert(s.writes==2 && s.syncs==1);
    } else if(s.job==BOUNDED_PASS) {
        static const enum job steps[]={VERIFY_PASS,WRITE_PASS,WRITE_PASS,
                                      BOUNDED_PASS,WRITE_PASS,WRITE_PASS};
        for(size_t i=0;i<sizeof(steps)/sizeof(*steps);++i) {
            s.next=steps[i];
            assert(f_mount(NULL,"0:",0)==FR_OK);
            assert(!(steps[i]==BOUNDED_PASS?kui_storage_session_reopen_bounded(card):
                     kui_storage_session_reopen(card,steps[i]==WRITE_PASS)));
            exercise(fs);
            if(steps[i]==BOUNDED_PASS) {
                uint8_t buf[512];
                assert(disk_read(0,buf,SCRATCH,1)==RES_OK && buf[0]==0xcd);
            }
        }
        assert(s.writes==4 && s.syncs==3);
    }
}

static void handoff(enum job job,enum fault f) {
    struct kui_storage_session card={0};
    FATFS fs;
    s.job=job==VERIFY_PASS || f==RETRY_OTHER?EDIT:
        f==RETRY_READONLY?MEDIA_READ:job>=REPORT_PASS?MEDIA_WRITE:BROWSE;
    assert(!(guarded()?kui_storage_session_open_media(&card,writable()):
                       kui_storage_session_open(&card,writable())));
    s.caller=true;
    assert(card.sci2 && f_mount(&fs,"0:",1)==FR_OK);
    if(f==OK) refuse_foreign_owner(&card);
    if(f==LIVE_READ || f==LIVE_WRITE) {
        /* Even an explicitly requested final report cannot write after
         * an earlier failure, including a write that reached the card. */
        (void)lookup(f==LIVE_WRITE?RETRY_WRITE:LIVE_READ);
    }
    uint64_t before=job==SCAN_RETRY?lookup(f):0;
    if(f==CLOSED) assert(f_mount(NULL,"0:",0)==FR_OK);
    s.next=job;s.dismount=true;s.fault=f;
    s.stop=f==STOP_HELD || (job==REPORT_PASS && (f==LIVE_READ || f==LIVE_WRITE));
    unsigned writes=s.writes;
    const char *problem=job==SCAN_RETRY?kui_storage_session_retry_read(&card,before):
        job==REPORT_PASS?kui_storage_session_reopen_report(&card):
        job==BOUNDED_PASS?kui_storage_session_reopen_bounded(&card):
        kui_storage_session_reopen(&card,job==WRITE_PASS);
    bool stopping=f>=STOP_HELD && f<=STOP_PROMOTE;
    bool ok=f==OK || f==CLOSED || f==RETRY_LOOKUP || (job==REPORT_PASS && stopping);
    assert((!problem)==ok && s.writes==writes);
    assert(kui_storage_session_owned()==ok && card.connected==ok && card.sci2==ok);
    if(job==SCAN_RETRY && f==STOP_HELD) {
        /* Stop cannot mask the prior failed read. No retry was authorized. */
        assert(s.stop && kui_sci2_storage_faulted());
    } else if(stopping) {
        assert(s.stop && !kui_sci2_storage_faulted());
        if(!ok) assert(kui_storage_session_stopped(problem));
    }
    if(f==STOP_HELD && !ok) assert(s.opens==2);
    if(f>=RETRY_CRC || f==RELEASE || f==UNMOUNT || f==PENDING_RELEASE || f==LIVE_SWAP ||
       f==SYNC || f==SYNC_SWAP || f==LIVE_READ || f==LIVE_WRITE) assert(s.opens==2);
    if(ok) {
        assert(s.job==job && !*kui_sci2_failure() && !*kui_sci2_failed_request());
        assert(kui_sci2_native_first_write_pending()==writable());
        exercise(&fs);
        assert(!kui_sci2_native_first_write_pending());
        assert(s.writes==writes+writable());
        if(f==OK) continue_job(&card,&fs);
        assert(!kui_storage_session_close(&card));
    }
    assert(!kui_storage_session_close(&card));
}

static void special_scenario(enum job job,enum fault f,unsigned offset) {
    s.start=offset;
    if(job==CARD_CHECK || job==CHECK_UI) check_card(job,f);
    else handoff(job,f);
    assert(!kui_storage_session_owned() && !s.port && !s.alt && !s.mounted && !s.transfer && !s.rx);
    assert(s.opens==s.closes && !kui_media_read_cache_active() && (disk_status(0)&STA_NOINIT));
    assert(!kui_sci2_active() && !kui_sci2_expected_card());
    if(f==MOVED || f==HISTORY_SWAP || f==SWAP || f==LIVE_SWAP || f==LAST_BYTE ||
       f==SYNC || f==SYNC_SWAP || f==UNMOUNT || f==RELEASE || f==PENDING_RELEASE ||
       f==LIVE_WRITE || f==LIVE_READ || f==RETRY_WRITE || f==RETRY_FAULT) assert(kui_sci2_storage_blocked());
    if(kui_sci2_storage_blocked()) {
        struct kui_storage_session report={0};
        unsigned opens=s.opens;
        kui_sci2_reset_failure();
        assert(*kui_sci2_failure() && !s.resumes);
        if(f==LIVE_READ || f==LIVE_WRITE || f==RETRY_WRITE) {
            char request[KUI_SCI2_REQUEST_CAP];
            snprintf(request,sizeof(request),"%s LBA %u  blocks 1",
                f==LIVE_READ?"Read":"Write",s.start+SCRATCH);
            assert(!strcmp(request,kui_sci2_failed_request()));
            assert(!strcmp(kui_sci2_failure(),f==LIVE_READ?
                "SCI2 read / timeout":"SCI2 write timeout w=0"));
        } else if(job!=SCAN_RETRY && (f==UNMOUNT || f==SYNC || f==LIVE_SWAP))
            assert(!*kui_sci2_failed_request());
        assert(kui_storage_session_open_report(&report) && s.opens==opens);
    } else assert(s.pauses==s.resumes);
}

static bool special_cases(const char *fmt) {
    static const enum fault check[]={OK,STOP_HELD,STOP_FIRST,STOP_SECOND,SCIF,IDE,NO_RAM,
        AUDIO,RESET,PENDING,BUSY,REFUSED,NO_CARD,NO_ID,BAD_FS,TOO_SHORT,SAMPLE_CRC,SAMPLE_CLOSE,
        SAMPLE_SWAP,REOPEN_FAIL,CAPACITY,ADDRESS,SWAP,PARTITION,LAST_BYTE,STREAM_CRC};
    static const enum fault ui[]={UNMOUNT,LIVE_SWAP,RELEASE};
    static const enum fault reopen[]={OK,CLOSED,STOP_HELD,STOP_FIRST,NO_RAM,NO_CARD,NO_ID,BAD_FS,
        REOPEN_FAIL,CAPACITY,ADDRESS,HISTORY_SWAP,MOVED,SAMPLE_CRC,UNMOUNT,RELEASE,PENDING_RELEASE};
    static const enum fault stream[]={STOP_SECOND,PARTITION,LAST_BYTE,STREAM_CRC};
    static const enum fault writer[]={STOP_PROMOTE,PROMOTE};
    static const enum fault finish[]={LIVE_SWAP,LIVE_READ,LIVE_WRITE,SYNC,SYNC_SWAP};
    static const enum fault retry[]={RETRY_LOOKUP,RETRY_CRC,RETRY_WRITE,RETRY_STALE,RETRY_OTHER,
        RETRY_NO_ERROR,RETRY_DUPLICATE,RETRY_CHANGED,RETRY_FAULT,RETRY_UNSAFE,RETRY_READONLY};
    static const struct {
        enum job first,last;
        const enum fault *faults;
        size_t count;
    } groups[]={
#define GROUP(first,last,array) {first,last,array,sizeof(array)/sizeof(*(array))}
        GROUP(CARD_CHECK,CHECK_UI,check), GROUP(CHECK_UI,CHECK_UI,ui),
        GROUP(BOUNDED_PASS,SCAN_RETRY,reopen), GROUP(VERIFY_PASS,SCAN_RETRY,stream),
        GROUP(WRITE_PASS,SCAN_RETRY,writer), GROUP(VERIFY_PASS,VERIFY_PASS,finish),
        GROUP(REPORT_PASS,REPORT_PASS,finish), GROUP(SCAN_RETRY,SCAN_RETRY,retry)
#undef GROUP
    };
    unsigned cases=0;
    for(size_t i=0;i<sizeof(groups)/sizeof(*groups);i++)
        for(enum job j=groups[i].first;j<=groups[i].last;j++)
            for(size_t k=0;k<groups[i].count;k++) for(unsigned layout=0;layout<2;layout++) {
                enum fault f=groups[i].faults[k];
                if(!layout && (f==PARTITION || f==PROMOTE || f==MOVED)) continue;
                if(!run_case(fmt,j,f,layout,special_scenario)) return false;
                ++cases;
            }
    printf("PASS SCI2 diagnostics, saved jobs, scan retry and reports on %s, %u cases\n",fmt,cases);
    return true;
}
