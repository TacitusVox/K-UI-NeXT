/* SPDX-License-Identifier: GPL-3.0-only */
/* Real FatFs and GUI trial code. Substitute an image-backed card for the two
 * device owners and inject faults at the corresponding mount only. */
#define _POSIX_C_SOURCE 200809L
#include "sci2_trial.h"
#include "sci2_gate.h"
#include "sci2_session.h"
#include "platform.h"
#if KUI_SCI2_SPECIAL_GUI
#include "storage_session.h"
#include "sci2_check.h"
#include "diskio.h"
#endif
#include "kui/media.h"
#include "kui/runtime.h"
#include <assert.h>
#include <kos/timer.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

enum { CHUNK=147*512, TOTAL=8*CHUNK+1024 };
enum fault { NORMAL, EARLY_STOP, MOUNT_ERROR, READ_ERROR, BUS_ERROR, SHORT_READ, BAD_RUN, ALTERED, STOP_STREAM,
             WRONG_OWNER, WRONG_GUARD, SHORT_WRITE,
             STOP_WRITE, BAD_SYNC, CLOSE_ERROR, CORRUPT, STOP_VERIFY, REMOVE_ERROR, QUARANTINE,
#if KUI_SCI2_SPECIAL_GUI
             BAD_ACCESS, BAD_UNMOUNT, CLEANUP_ID, CLEANUP_GUARD, CLEANUP_DATA,
             STOP_CLEANUP, LOST_FINAL, BAD_FINAL_ACCESS,
#endif
             END_FAULTS };
static const char *const expected[]={
    [NORMAL]="", [EARLY_STOP]="", [STOP_STREAM]="", [STOP_WRITE]="", [STOP_VERIFY]="",
    [MOUNT_ERROR]="bounded mount failed",
#if KUI_SCI2_SPECIAL_GUI
    [READ_ERROR]="reference read FatFs=1",
    [BAD_ACCESS]="SCI2 trial access mode changed",
    [BAD_FINAL_ACCESS]="SCI2 trial access mode changed",
    [BAD_UNMOUNT]="SCI2 trial unmount failed",
    [CLEANUP_ID]="cleanup scratch cluster changed",
    [CLEANUP_GUARD]="cleanup guard mismatch",
    [CLEANUP_DATA]="cleanup payload mismatch",
    [STOP_CLEANUP]="",
    [LOST_FINAL]="final card changed",
    [REMOVE_ERROR]="cleanup remove scratch FatFs=7",
#else
    [READ_ERROR]="original read FatFs=1",
    [REMOVE_ERROR]="verify remove scratch FatFs=7",
#endif
    [BUS_ERROR]="SCI2 bus error",
    [SHORT_READ]="bounded short read",
    [BAD_RUN]="bounded 64K data mismatch",
    [ALTERED]="stream 4K data mismatch",
    [WRONG_OWNER]="write device open failed",
    [WRONG_GUARD]="write end guard mismatch",
    [SHORT_WRITE]="write short write",
    [BAD_SYNC]="write sync scratch FatFs=1",
    [CLOSE_ERROR]="write device close failed",
    [CORRUPT]="verify payload mismatch",
    [QUARANTINE]="stream device close failed"
};
static struct {
    enum fault fault;
    unsigned pass,active,sci2_writes,syncs,removed,writes;
    unsigned sequential[3],sparse[3];
    bool writable,injected,cancel,quarantine;
    char reason[51];
} s;
static FILE *card;
static uint64_t capacity;
static uint8_t sample[512*1024];
static const char *const sentinel="0:/KUI/SCI2/TR0001.TMP";

void kui_log(const char *fmt,...) {
    va_list ap;
    va_start(ap,fmt);
    vprintf(fmt,ap);
    va_end(ap);
    puts("");
}
uint64_t timer_us_gettime64(void) {static uint64_t us;return us+=500;}
bool kui_cancelled(void) {return s.cancel;}
bool kui_sci2_quarantined(void) {return s.quarantine;}
void kui_sci2_note_failure(const char *reason) {
    assert(*reason && strlen(reason)<sizeof(s.reason));
    if(!s.reason[0]) strcpy(s.reason,reason);
}

static bool inject(enum fault fault) {
    if(s.fault!=fault || s.injected) return false;
    s.injected=true;
    return true;
}
static uint64_t blocks(void *ctx) {(void)ctx;return capacity;}
static int read_card(void *ctx,uint32_t sector,size_t count,uint8_t *data) {
    (void)ctx;
    assert(sector+count<=capacity);
    if(s.active==2 && inject(MOUNT_ERROR)) return -1;
    return fseeko(card,(off_t)sector*512,SEEK_SET) || fread(data,512,count,card)!=count?-1:0;
}
static int write_card(void *ctx,uint32_t sector,size_t count,const uint8_t *data) {
    (void)ctx;
    assert(s.active==0 || s.active>=4);
#if KUI_SCI2_SPECIAL_GUI
    assert(!s.active || (s.writable && (s.active==4 || s.active==5 || s.active==7)));
#endif
    if(s.active) ++s.writes;
    assert(sector+count<=capacity);
    return fseeko(card,(off_t)sector*512,SEEK_SET) || fwrite(data,512,count,card)!=count?-1:0;
}
static int sync_card(void *ctx) {
    (void)ctx;
    assert(!s.active || s.writable);
    if(s.active==5) {
        ++s.syncs;
        if(inject(BAD_SYNC)) return -1;
    }
    return fflush(card);
}
static const struct kui_media_ops media={NULL,blocks,read_card,write_card,sync_card};

#if KUI_SCI2_SPECIAL_GUI
bool kui_sci2_storage_faulted(void) {return s.quarantine;}
void kui_sci2_halt(const char *reason) {s.quarantine=true;kui_sci2_note_failure(reason);}
static void set_view(bool writable) {
    if(writable) kui_media_set(&media);
    else {
        const struct kui_volume view={0,(uint32_t)capacity,false};
        assert(kui_media_boot_view(&media,&view));
    }
}
static const char *reopen_trial(struct kui_storage_session *session,bool writable,bool bounded) {
    assert(s.active && session->connected && session->sci2 && !s.cancel && !s.quarantine);
    kui_media_set(NULL);
    s.active=0;
    *session=(struct kui_storage_session){0};
    if(s.pass==3 && inject(QUARANTINE)) {s.quarantine=true;return "stream device close failed";}
    if(s.pass==5 && inject(CLOSE_ERROR)) return "write device close failed";
    ++s.pass;
    assert(s.pass<=(s.writable?8u:4u));
    assert(writable==(s.writable && (s.pass==4 || s.pass==5 || s.pass==7 || s.pass==8)));
    assert(bounded==(s.pass==2 || s.pass==6));
    if(s.pass==5 && inject(WRONG_OWNER)) return "write device open failed";
    if(s.pass==(s.writable?8u:4u)) {
        if(inject(LOST_FINAL)) return "final card changed";
        if(inject(BAD_FINAL_ACCESS)) writable=!writable;
    }
    s.active=s.pass;
    set_view(writable);
    session->connected=session->sci2=true;
    return NULL;
}
const char *kui_storage_session_reopen_bounded(struct kui_storage_session *session) {
    return reopen_trial(session,false,true);
}
const char *kui_storage_session_reopen(struct kui_storage_session *session,bool writable) {
    return reopen_trial(session,writable,false);
}

FRESULT __real_f_open(FIL *,const TCHAR *,BYTE);
FRESULT __wrap_f_open(FIL *file,const TCHAR *path,BYTE mode) {
    FRESULT r=__real_f_open(file,path,mode);
    if(s.active==7 && r==FR_OK && inject(CLEANUP_ID)) ++file->obj.sclust;
    return r;
}
FRESULT __real_f_mount(FATFS *,const TCHAR *,BYTE);
FRESULT __wrap_f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {
    FRESULT r=__real_f_mount(fs,path,opt);
    if(!fs && s.active==2 && inject(BAD_UNMOUNT)) return FR_DISK_ERR;
    return r;
}
#else
static bool open_pass(uint64_t count,bool legacy,bool writable,bool stream) {
    assert(!s.active && !s.quarantine && !s.cancel && count==capacity);
    ++s.pass;
    assert(s.pass<=(s.writable?6u:3u));
    assert(legacy==(s.pass==1 || s.pass==4 || s.pass==6));
    if(!legacy) {
        assert(writable==(s.pass==5) && stream==(s.pass!=2));
        if(writable && inject(WRONG_OWNER)) return false;
    }
    s.active=s.pass;
    if(legacy || writable) kui_media_set(&media);
    else {
        struct kui_volume view={0,(uint32_t)capacity,false};
        assert(kui_media_boot_view(&media,&view));
    }
    return true;
}
bool kui_sci2_legacy_open(uint64_t count) {return open_pass(count,true,true,false);}
bool kui_sci2_open(bool writable,bool stream,uint64_t count) {return open_pass(count,false,writable,stream);}
static void release(void) {
    assert(s.active);
    kui_media_set(NULL);
    s.active=0;
}
bool kui_sci2_legacy_close(void) {
    assert(s.active==1 || s.active==4 || s.active==6);
    release();
    return true;
}
bool kui_sci2_close(void) {
    assert(s.active==2 || s.active==3 || s.active==5);
    release();
    if(s.pass==3 && inject(QUARANTINE)) {s.quarantine=true;return false;}
    return !(s.pass==5 && inject(CLOSE_ERROR));
}
#endif

FRESULT __real_f_read(FIL *,void *,UINT,UINT *);
FRESULT __wrap_f_read(FIL *file,void *dst,UINT count,UINT *done) {
    if(s.active==1 && inject(READ_ERROR)) return FR_DISK_ERR;
    if(s.active==2 && inject(BUS_ERROR)) {
        kui_sci2_note_failure("SCI2 bus error");
        return FR_DISK_ERR;
    }
    FRESULT r=__real_f_read(file,dst,count,done);
    if(r!=FR_OK || *done!=count) return r;
    if(s.active>=1 && s.active<=3) {
        if(count==65536) ++s.sequential[s.active-1];
        else if(count==4096) ++s.sparse[s.active-1];
    }
    if(s.active==3 && inject(STOP_STREAM)) s.cancel=true;
    if(s.active==2 && inject(SHORT_READ)) --*done;
    if((s.active==2 && count==65536 && inject(BAD_RUN)) ||
       (s.active==3 && count==4096 && inject(ALTERED)) ||
       (s.active==5 && f_tell(file)==TOTAL && inject(WRONG_GUARD)) ||
       (s.active==6 && count==CHUNK && inject(CORRUPT))) ((uint8_t *)dst)[0]^=1;
    if(s.active==6 && f_tell(file)==TOTAL && inject(STOP_VERIFY)) s.cancel=true;
#if KUI_SCI2_SPECIAL_GUI
    if(s.active==7 && ((count==512 && inject(CLEANUP_GUARD)) ||
                       (count==CHUNK && inject(CLEANUP_DATA)))) ((uint8_t *)dst)[0]^=1;
    if(s.active==7 && f_tell(file)==TOTAL && inject(STOP_CLEANUP)) s.cancel=true;
#endif
    return r;
}
FRESULT __real_f_write(FIL *,const void *,UINT,UINT *);
FRESULT __wrap_f_write(FIL *file,const void *src,UINT count,UINT *done) {
    assert(!s.active || s.writable);
    if(s.active==5) {
        assert(count==CHUNK && f_tell(file)==512+s.sci2_writes*CHUNK);
        ++s.sci2_writes;
        if(inject(SHORT_WRITE)) count-=512;
        if(inject(STOP_WRITE)) s.cancel=true;
    }
    return __real_f_write(file,src,count,done);
}
FRESULT __real_f_unlink(const TCHAR *);
FRESULT __wrap_f_unlink(const TCHAR *path) {
#if KUI_SCI2_SPECIAL_GUI
    assert(s.active==7 && !s.cancel && strcmp(path,sentinel));
#else
    assert(s.active==6 && !s.cancel && strcmp(path,sentinel));
#endif
    if(inject(REMOVE_ERROR)) return FR_DENIED;
    ++s.removed;
    return __real_f_unlink(path);
}

static void fixture(bool seed) {
    FATFS fs;
    kui_media_set(&media);
    assert(kui_mount(&fs,kui_log));
    if(seed) {
        assert(f_mkdir("0:/KUI")==FR_OK && f_mkdir("0:/KUI/SCI2")==FR_OK);
        assert(kui_write_new_file(sentinel,"KEEP",4,kui_log));
        assert(kui_write_new_file(KUI_RUNTIME_PATH,sample,sizeof(sample),kui_log));
    } else {
        FIL f;
        uint8_t buf[8192];
        UINT n;
        assert(f_open(&f,sentinel,FA_READ)==FR_OK && f_size(&f)==4);
        assert(f_read(&f,buf,4,&n)==FR_OK && n==4 && !memcmp(buf,"KEEP",4) && f_close(&f)==FR_OK);
        assert(f_open(&f,KUI_RUNTIME_PATH,FA_READ)==FR_OK && f_size(&f)==sizeof(sample));
        for(unsigned pos=0;pos<sizeof(sample);pos+=sizeof(buf)) {
            assert(f_read(&f,buf,sizeof(buf),&n)==FR_OK && n==sizeof(buf));
            assert(!memcmp(buf,sample+pos,n));
        }
        assert(f_close(&f)==FR_OK);
    }
    assert(f_mount(NULL,"0:",0)==FR_OK);
    kui_media_set(NULL);
}

static void run(enum fault f,bool writable) {
    memset(&s,0,sizeof(s));
    s.fault=f;
    s.writable=writable;
    s.cancel=f==EARLY_STOP;
#if KUI_SCI2_SPECIAL_GUI
    struct kui_storage_session session={.connected=true,.sci2=true};
    set_view(inject(BAD_ACCESS));
    if(!s.cancel) s.active=s.pass=1;
    assert(kui_sci2_native_trial(&session,writable)==(f==NORMAL));
    if(f==NORMAL) {
        assert(s.active==(writable?8u:4u) && session.sci2 && session.connected);
        assert(disk_initialize(0)==(writable?0:STA_PROTECT));
    }
    if(f==QUARANTINE || f==BAD_UNMOUNT || f==BAD_ACCESS || f==BAD_FINAL_ACCESS) {
        assert(s.quarantine && !kui_sci2_native_trial(&session,writable));
    }
    s.active=0;
    kui_media_set(NULL);
    assert(s.removed==(writable && (f==NORMAL || f==LOST_FINAL || f==BAD_FINAL_ACCESS)));
#else
    assert(kui_sci2_trial(capacity,writable)==(f==NORMAL));
    assert(!s.active && s.removed==(writable && f==NORMAL));
#endif
    assert(!strcmp(s.reason,expected[f]));
    assert(s.injected==(f!=NORMAL && f!=EARLY_STOP));
    if(f==NORMAL) {
        for(unsigned i=0;i<3;i++) assert(s.sequential[i]==8 && s.sparse[i]==4);
        if(writable) assert(s.sci2_writes==8 && s.syncs>0 && s.writes>0);
#if !KUI_SCI2_SPECIAL_GUI
        assert(s.pass==(writable?6u:3u));
#endif
    }
    if(!writable) assert(!s.writes && !s.sci2_writes && !s.syncs);
    if(f==EARLY_STOP) assert(!s.pass);
    if(f<=STOP_STREAM && f!=NORMAL) assert(s.pass<4);
    if(f==STOP_STREAM || f==QUARANTINE) assert(s.pass==3);
    if(f==WRONG_OWNER || f==WRONG_GUARD) assert(!s.sci2_writes);
    if(f==STOP_WRITE || f==SHORT_WRITE) assert(s.sci2_writes==1 && s.pass==5);
    if(f==BAD_SYNC) assert(s.syncs==1 && s.pass==5);
    if(f==CLOSE_ERROR) assert(s.pass==5);
#if !KUI_SCI2_SPECIAL_GUI
    if(f==QUARANTINE) {assert(s.quarantine && !kui_sci2_trial(capacity,writable));s.quarantine=false;}
#endif
    fixture(false);
}

int main(int argc,char **argv) {
    struct stat st;
    assert(argc==2 && !lstat(argv[1],&st) && S_ISREG(st.st_mode));
    capacity=(uint64_t)st.st_size/512;
    card=fopen(argv[1],"r+b");assert(card);
    kui_pattern(sample,0,sizeof(sample));
    fixture(true);
    for(enum fault f=NORMAL;f<END_FAULTS;++f) {
        bool read_test=f<=STOP_STREAM || f==QUARANTINE;
#if KUI_SCI2_SPECIAL_GUI
        read_test=read_test || f==BAD_ACCESS || f==BAD_UNMOUNT || f==LOST_FINAL || f==BAD_FINAL_ACCESS;
#endif
        if(read_test) run(f,false);
        run(f,true);
    }
    assert(!fclose(card));
    puts("PASS SCI2 trial: read-only comparisons, guarded writes, ownership, faults and cancellation");
    return 0;
}
