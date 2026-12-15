/* SPDX-License-Identifier: GPL-3.0-only */
/* Real FatFs and GUI trial code. Substitute an image-backed card for the two
 * device owners and inject faults at the corresponding mount only. */
#define _POSIX_C_SOURCE 200809L
#include "sci2_trial.h"
#include "sci2_gate.h"
#include "sci2_session.h"
#include "platform.h"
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
             STOP_WRITE, BAD_SYNC, CLOSE_ERROR, CORRUPT, STOP_VERIFY, REMOVE_ERROR, QUARANTINE };
static const char *const expected[]={
    [NORMAL]="", [EARLY_STOP]="", [STOP_STREAM]="", [STOP_WRITE]="", [STOP_VERIFY]="",
    [MOUNT_ERROR]="bounded mount failed",
    [READ_ERROR]="original read FatFs=1",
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
    [REMOVE_ERROR]="verify remove scratch FatFs=7",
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
    assert(s.active==6 && !s.cancel && strcmp(path,sentinel));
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
    assert(kui_sci2_trial(capacity,writable)==(f==NORMAL));
    assert(!strcmp(s.reason,expected[f]));
    assert(!s.active && s.removed==(writable && f==NORMAL));
    assert(s.injected==(f!=NORMAL && f!=EARLY_STOP));
    if(f==NORMAL) {
        for(unsigned i=0;i<3;i++) assert(s.sequential[i]==8 && s.sparse[i]==4);
        if(writable) assert(s.pass==6 && s.sci2_writes==8 && s.syncs>0 && s.writes>0);
        else assert(s.pass==3);
    }
    if(!writable) assert(!s.writes && !s.sci2_writes && !s.syncs);
    if(f==EARLY_STOP) assert(!s.pass);
    if(f<=STOP_STREAM && f!=NORMAL) assert(s.pass<4);
    if(f==STOP_STREAM || f==QUARANTINE) assert(s.pass==3);
    if(f==WRONG_OWNER || f==WRONG_GUARD) assert(!s.sci2_writes);
    if(f==STOP_WRITE || f==SHORT_WRITE) assert(s.sci2_writes==1 && s.pass==5);
    if(f==BAD_SYNC) assert(s.syncs==1 && s.pass==5);
    if(f==CLOSE_ERROR) assert(s.pass==5);
    if(f==QUARANTINE) {assert(s.quarantine && !kui_sci2_trial(capacity,writable));s.quarantine=false;}
    fixture(false);
}

int main(int argc,char **argv) {
    struct stat st;
    assert(argc==2 && !lstat(argv[1],&st) && S_ISREG(st.st_mode));
    capacity=(uint64_t)st.st_size/512;
    card=fopen(argv[1],"r+b");assert(card);
    kui_pattern(sample,0,sizeof(sample));
    fixture(true);
    for(enum fault f=NORMAL;f<=QUARANTINE;++f) {
        if(f<=STOP_STREAM || f==QUARANTINE) run(f,false);
        run(f,true);
    }
    assert(!fclose(card));
    puts("PASS SCI2 trial: read-only comparisons, guarded writes, ownership, faults and cancellation");
    return 0;
}
