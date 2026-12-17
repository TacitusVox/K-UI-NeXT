/* SPDX-License-Identifier: GPL-3.0-only */
#include "sci2_trial.h"
#include "sci2_gate.h"
#include "sci2_session.h"
#include "platform.h"
#include "kui/runtime.h"
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_check.h"
#include "storage_session.h"
#include "diskio.h"
#endif
#include <kos/timer.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SAMPLE=512*1024, RUN=64*1024, SHORT=4096, GUARD=512,
       CHUNK=147*512, PAYLOAD=8*CHUNK, TRAILER=GUARD+PAYLOAD, TOTAL=TRAILER+GUARD };
#define SCRATCH_DIR "0:/KUI/SCI2"

enum pass { REFERENCE, BOUNDED, STREAM, RESERVE, WRITE, VERIFY, CLEANUP };
static const char *const names[]={
#if KUI_SCI2_SPECIAL_GUI
    "reference",
#else
    "original",
#endif
    "bounded","stream","reserve","write","verify","cleanup"
};
struct trial {
    _Alignas(32) uint8_t reference[SAMPLE],buffer[CHUNK];
    char path[40];
    uint32_t cookie,cluster;
};

struct times { uint64_t us,max; };
static void add_time(struct times *t,uint64_t start) {
    uint64_t elapsed=timer_us_gettime64()-start;
    t->us+=elapsed;
    if(elapsed>t->max) t->max=elapsed;
}
static void report(enum pass p,const char *what,unsigned bytes,struct times t) {
    kui_log("SCI2 %s %s %" PRIu64 " KiB/s max_us=%" PRIu64,names[p],what,
        t.us?(uint64_t)bytes*1000000/1024/t.us:0,t.max);
}
/* Record the failed step before cleanup can obscure it. A more specific
 * transport failure reported inside the operation keeps precedence. */
static bool failure(enum pass p,const char *step,FRESULT r) {
    char reason[51];
    if(r==FR_OK) snprintf(reason,sizeof(reason),"%s %s",names[p],step);
    else snprintf(reason,sizeof(reason),"%s %s FatFs=%u",names[p],step,(unsigned)r);
    kui_sci2_note_failure(reason);
    return false;
}
static bool transfer(enum pass p,FIL *file,uint8_t *data,unsigned size,bool write) {
    UINT done=0;
    FRESULT r=write?f_write(file,data,size,&done):f_read(file,data,size,&done);
    if(r!=FR_OK) return failure(p,write?"write":"read",r);
    return done==size || failure(p,write?"short write":"short read",FR_OK);
}
static bool seek(enum pass p,FIL *file,unsigned pos) {
    FRESULT r=f_lseek(file,pos);
    if(r!=FR_OK) return failure(p,"seek",r);
    return f_tell(file)==pos || failure(p,"wrong seek position",FR_OK);
}

/* The first pass supplies the expected bytes for both layouts. Include seeks
 * in the short-read timing, but never the comparison or the mount. */
static bool sample(struct trial *t,enum pass p) {
    static const unsigned pages[]={121,13,95,41};
    FIL f;
    FRESULT r=f_open(&f,KUI_RUNTIME_PATH,FA_READ);
    if(r!=FR_OK) return failure(p,"open runtime.kui",r);
    struct times seq={0},sparse={0};
    bool ok=f_size(&f)>=SAMPLE || failure(p,"runtime.kui too small",FR_OK);
    for(unsigned pos=0;ok && pos<SAMPLE;pos+=RUN) {
        if(kui_cancelled()) {ok=false;break;}
        uint8_t *dest=p==REFERENCE?t->reference+pos:t->buffer;
        uint64_t start=timer_us_gettime64();
        ok=transfer(p,&f,dest,RUN,false);
        add_time(&seq,start);
        if(ok && p!=REFERENCE && memcmp(dest,t->reference+pos,RUN))
            ok=failure(p,"64K data mismatch",FR_OK);
    }
    for(unsigned i=0;ok && i<sizeof(pages)/sizeof(*pages);++i) {
        if(kui_cancelled()) {ok=false;break;}
        unsigned pos=pages[i]*SHORT;
        uint64_t start=timer_us_gettime64();
        ok=seek(p,&f,pos) && transfer(p,&f,t->buffer,SHORT,false);
        add_time(&sparse,start);
        if(ok && memcmp(t->buffer,t->reference+pos,SHORT))
            ok=failure(p,"4K data mismatch",FR_OK);
    }
    r=f_close(&f);
    if(r!=FR_OK) return failure(p,"close runtime.kui",r);
    if(!ok) return false;
    report(p,"8x64K",SAMPLE,seq);
    report(p,"4x4K",SHORT*(sizeof(pages)/sizeof(*pages)),sparse);
    return true;
}

static bool create(struct trial *t,FIL *f) {
    FRESULT r=f_mkdir(SCRATCH_DIR);
    if(r!=FR_OK && r!=FR_EXIST) return failure(RESERVE,"mkdir SCI2",r);
    for(unsigned id=1;id<=32 && !kui_cancelled();++id) {
        snprintf(t->path,sizeof(t->path),SCRATCH_DIR "/TR%04u.TMP",id);
        r=f_open(f,t->path,FA_WRITE|FA_CREATE_NEW);
        if(r==FR_EXIST) continue;
        if(r!=FR_OK) return failure(RESERVE,"create scratch",r);
        kui_log("SCI2 scratch %s",t->path+2);
        return true;
    }
    if(kui_cancelled()) return false;
    return failure(RESERVE,"no free scratch name",FR_OK);
}

static bool guard(struct trial *t,FIL *f,unsigned pos) {
    kui_pattern(t->reference,(uint64_t)t->cookie+pos,GUARD);
    if(!seek(WRITE,f,pos) || !transfer(WRITE,f,t->buffer,GUARD,false)) return false;
    return !memcmp(t->buffer,t->reference,GUARD) ||
        failure(WRITE,pos?"end guard mismatch":"start guard mismatch",FR_OK);
}

/* Only overwrite the preallocated payload after checking both guards.
 * A protected verification cannot remove a file. On the cleanup mount,
 * prove its size, first cluster, guards and every byte again before unlink. */
static bool scratch(struct trial *t,enum pass p) {
    FIL f;
    FRESULT r;
    bool ok=true;
    if(p==RESERVE) {
        if(!create(t,&f)) return false;
    } else {
        r=f_open(&f,t->path,FA_READ|(p==WRITE?FA_WRITE:0));
        if(r!=FR_OK) return failure(p,"open scratch",r);
        if(f_size(&f)!=TOTAL) ok=failure(p,"scratch size changed",FR_OK);
        else if(f.obj.sclust!=t->cluster) ok=failure(p,"scratch cluster changed",FR_OK);
    }

    struct times writes={0};
    if(ok && p==WRITE) ok=guard(t,&f,0) && guard(t,&f,TRAILER) && seek(p,&f,GUARD);
    unsigned end=p==WRITE?TRAILER:TOTAL;
    for(unsigned pos=p==WRITE?GUARD:0;ok && pos<end;) {
        if(kui_cancelled()) {ok=false;break;}
        bool payload=pos>=GUARD && pos<TRAILER;
        unsigned size=payload?CHUNK:GUARD;
        /* Distinct seed bytes ensure that skipping a write cannot pass. */
        uint32_t seed=t->cookie^(payload && p==RESERVE?UINT32_C(0x80000000):0);
        kui_pattern(t->reference,(uint64_t)seed+pos,size);
        if(p>=VERIFY) {
            ok=transfer(p,&f,t->buffer,size,false);
            if(ok && memcmp(t->buffer,t->reference,size))
                ok=failure(p,payload?"payload mismatch":"guard mismatch",FR_OK);
        } else {
            uint64_t start=timer_us_gettime64();
            ok=transfer(p,&f,t->reference,size,true);
            add_time(&writes,start);
        }
        if(!ok) kui_log("SCI2 scratch %s failed at offset %u",names[p],pos);
        pos+=size;
    }
    if(p==RESERVE) t->cluster=f.obj.sclust;
    if(ok && p<VERIFY) {
        uint64_t start=timer_us_gettime64();
        /* f_close would retry a failed f_sync. Let unmount discard this
         * handle on sync failure, preserving the file for diagnosis. */
        r=f_sync(&f);
        if(r!=FR_OK) return failure(p,"sync scratch",r);
        if(p==WRITE) {
            uint64_t sync=timer_us_gettime64()-start;
            report(p,"8x147",PAYLOAD,writes);
            kui_log("SCI2 scratch sync_us=%" PRIu64,sync);
        }
    }
    r=f_close(&f);
    if(r!=FR_OK) return failure(p,"close scratch",r);
    if(!ok || kui_cancelled()) return false;
#if KUI_SCI2_SPECIAL_GUI
    if(p!=CLEANUP) return true;
#else
    if(p!=VERIFY) return true;
#endif
    r=f_unlink(t->path);
    return r==FR_OK || failure(p,"remove scratch",r);
}

#if KUI_SCI2_SPECIAL_GUI
static bool ready(const struct kui_storage_session *card,bool writable,const char *fault) {
    if(fault) {
        if(!kui_storage_session_stopped(fault)) kui_sci2_note_failure(fault);
        return false;
    }
    if(kui_cancelled() || kui_sci2_storage_faulted()) return false;
    if(!card->connected || !card->sci2 || disk_initialize(0)!=(writable?0:STA_PROTECT)) {
        kui_sci2_halt("SCI2 trial access mode changed");
        return false;
    }
    return true;
}

/* The existing selection supplies the protected reference. Compare independently
 * initialized bounded and full-width readers. No pass may switch to another card
 * or volume, and no writer may be requested until all read checks pass. */
static bool run(struct trial *t,enum pass p,struct kui_storage_session *card) {
    const bool writable=p==RESERVE || p==WRITE || p==CLEANUP;
    if(kui_cancelled() || kui_sci2_storage_faulted()) return false;
    const char *fault=NULL;
    if(p==BOUNDED || p==VERIFY) fault=kui_storage_session_reopen_bounded(card);
    else if(p!=REFERENCE) fault=kui_storage_session_reopen(card,writable);
    if(!ready(card,writable,fault)) return false;
    FATFS fs;
    bool ok=kui_mount(&fs,kui_log);
    if(ok) ok=!kui_cancelled() && (p<=STREAM?sample(t,p):scratch(t,p));
    else failure(p,"mount failed",FR_OK);
    if(f_mount(NULL,"0:",0)!=FR_OK) {
        kui_sci2_halt("SCI2 trial unmount failed");
        return false;
    }
    return ok && !kui_sci2_storage_faulted() && !kui_cancelled();
}

bool kui_sci2_native_trial(struct kui_storage_session *card,bool writable) {
    if(!card || !card->sci2 || !card->connected || kui_cancelled() || kui_sci2_storage_faulted())
        return false;
    enum pass last=writable?CLEANUP:STREAM;
    kui_log(writable?"SCI2: compare reads, guarded scratch and protected verification":
                     "SCI2 Verify: protected reads only");
#else
static bool run(struct trial *t,enum pass p,uint64_t blocks) {
    bool legacy=p==REFERENCE || p==RESERVE || p==VERIFY;
    if(kui_cancelled() || kui_sci2_quarantined()) return false;
    bool opened=legacy?kui_sci2_legacy_open(blocks):kui_sci2_open(p==WRITE,p!=BOUNDED,blocks);
    if(!opened) return failure(p,"device open failed",FR_OK);
    FATFS fs;
    bool ok=kui_mount(&fs,kui_log);
    if(ok) {
        ok=!kui_cancelled() && (p<=STREAM?sample(t,p):scratch(t,p));
        FRESULT r=f_mount(NULL,"0:",0);
        if(r!=FR_OK) ok=failure(p,"unmount",r);
    } else ok=failure(p,"mount failed",FR_OK);
    bool closed=legacy?kui_sci2_legacy_close():kui_sci2_close();
    if(!closed) return failure(p,"device close failed",FR_OK);
    return ok && !kui_sci2_quarantined() && !kui_cancelled();
}

bool kui_sci2_trial(uint64_t blocks,bool writable) {
    if(!blocks || kui_cancelled() || kui_sci2_quarantined()) return false;
    enum pass last=writable?VERIFY:STREAM;
#endif
    struct trial *t=aligned_alloc(32,sizeof(*t));
    if(!t) {
        kui_log("SCI2 trial: insufficient workspace");
        kui_sci2_note_failure("Trial: insufficient memory");
        return false;
    }
    t->cookie=(uint32_t)timer_us_gettime64();
    bool ok=true;
    for(enum pass p=REFERENCE;p<=last;++p) {
#if KUI_SCI2_SPECIAL_GUI
        ok=run(t,p,card);
#else
        ok=run(t,p,blocks);
#endif
        if(!ok) {
            kui_log("SCI2 %s %s. Capture refused",names[p],kui_cancelled()?"stopped":"failed");
            break;
        }
        if(writable && p==STREAM) kui_log("SCI2 read checks passed. Checking guarded scratch writes");
    }
    free(t);
#if KUI_SCI2_SPECIAL_GUI
    if(!ok || kui_cancelled() || kui_sci2_storage_faulted()) return false;
    if(writable) kui_log("SCI2 scratch verified and removed");
    const char *fault=kui_storage_session_reopen(card,writable);
    return ready(card,writable,fault);
#else
    if(ok && writable) kui_log("SCI2 scratch verified after original SCI remount and removed");
    return ok;
#endif
}
