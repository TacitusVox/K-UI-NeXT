/* SPDX-License-Identifier: GPL-3.0-only */
/* Real comparison, storage gate, FatFs, diskio and partition parser. The
 * two device stubs expose an immutable image and can disagree at any stage. */
#define _POSIX_C_SOURCE 200809L
#include "sci2_check.h"
#include "sci2_gate.h"
#include "sci2_session.h"
#include "sci_audit.h"
#include "storage_session.h"
#include "platform.h"
#include "sci_sd_bus.h"
#include "kui/cd_audio.h"
#include "kui/media.h"
#include "kui/vmu_backing.h"
#include "diskio.h"
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum trial {
    OK, OTHER, IDE, OPTICAL, RESET, PENDING, HELD, BUSY, ACTIVE, QUARANTINE, CANCEL_BEFORE,
    NO_CARD, BAD_FS, TRUNCATED, NEW_SHORT, NEW_MISSING, NEW_SWAP, NEW_STOP, UNMOUNT, NEW_RELEASE,
    NEW_STOP_RELEASE, DRIVE_BUSY_AFTER, DEVICE_CHANGED,
    OLD_OPEN, OLD_MISSING, SWAP, SIZE, ADDRESS, START, COUNT, SHORT, LAST_BYTE,
    OLD_SWAP_AFTER, OLD_STOP, OLD_RELEASE, OLD_STOP_RELEASE, END
};
enum { VOLUME=96*1024*1024/512, OFFSET=32, N=KUI_SCI2_CHECK_SECTORS };
_Static_assert(N==64,"The diagnostic must compare 32 KiB");
static int image;
static bool exfat;
static struct {
    enum trial which;
    unsigned start,blocks,request,discoveries,connects,new_reads,old_reads;
    unsigned new_ids,old_ids,closes,disconnects;
    bool legacy,native,mounted,fs_ok,stop;
} s;
static struct kui_vmu_sd_identity card(void) {
    return (struct kui_vmu_sd_identity){.cid={1,42},.sectors=s.blocks,.high_capacity=exfat};
}
static void le32(uint8_t *p,uint32_t n) {
    for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(n>>(8*i));
}
static uint64_t capacity(void *ctx) {(void)ctx;return s.blocks;}
static int read_blocks(void *ctx,uint32_t lba,size_t count,uint8_t *dst) {
    (void)ctx;
    assert(s.legacy!=s.native && kui_block_range(lba,count,s.blocks));
    if(!lba && s.start) {
        assert(count==1u);
        memset(dst,0,512);
        dst[510]=0x55;dst[511]=0xaa;dst[446+4]=exfat?0x07:0x0c;
        le32(dst+446+8,s.start+(s.legacy && s.which==START));
        le32(dst+446+12,VOLUME-(s.which==TRUNCATED || (s.legacy && s.which==COUNT)));
        return 0;
    }
    assert(lba>=s.start && (lba-s.start)<VOLUME && count<=VOLUME-(lba-s.start));
    size_t bytes=count*512u;
    assert(pread(image,dst,bytes,(off_t)(lba-s.start)*512)==(ssize_t)bytes);
    if(s.native && s.which==BAD_FS && lba==s.start && disk_status(0)==STA_PROTECT)
        memset(dst,0,512);
    if(count==N) {
        assert(!((uintptr_t)dst&31u));
        if(s.native) {
            ++s.new_reads;
            if(s.which==NEW_STOP || s.which==NEW_STOP_RELEASE) s.stop=true;
            if(s.which==NEW_SHORT) return -1;
        } else {
            ++s.old_reads;
            if(s.which==OLD_STOP || s.which==OLD_STOP_RELEASE) s.stop=true;
            if(s.which==SHORT) return -1;
            if(s.which==LAST_BYTE) dst[bytes-1]^=1;
        }
    }
    return 0;
}
static int no_write(void *ctx,uint32_t lba,size_t count,const uint8_t *data) {
    (void)ctx;(void)lba;(void)count;(void)data;assert(0);return -1;
}
static int no_sync(void *ctx) {(void)ctx;assert(0);return -1;}
DRESULT __wrap_disk_write(BYTE d,const BYTE *p,LBA_t lba,UINT n) {
    (void)d;(void)p;(void)lba;(void)n;assert(0);return RES_ERROR;
}
FRESULT __real_f_mount(FATFS *,const TCHAR *,BYTE);
FRESULT __wrap_f_mount(FATFS *fs,const TCHAR *path,BYTE now) {
    assert(!s.legacy && s.native && !strcmp(path,"0:"));
    if(fs) assert(!s.mounted && now && disk_status(0)==STA_PROTECT);
    FRESULT r=__real_f_mount(fs,path,now);
    s.mounted=fs!=NULL;
    if(fs) s.fs_ok=r==FR_OK;
    return (!fs && s.which==UNMOUNT)?FR_DISK_ERR:r;
}
void kui_log(const char *fmt,...) {(void)fmt;}
bool kui_cancelled(void) {return s.stop;}
bool kui_disc_read_pending(void *ctx) {
    assert(!ctx);return s.which==PENDING || (s.closes && s.which==DRIVE_BUSY_AFTER);
}
bool kui_disc_reset_required(void) {return s.which==RESET;}
bool kui_cd_audio_owns_drive(void) {return s.which==OPTICAL;}
bool kui_storage_session_owned(void) {return s.which==HELD;}
bool kui_sci_audit_idle(void) {return s.which!=BUSY && !s.legacy;}
unsigned kui_storage_selected(void) {
    if(s.which==OTHER || (s.closes && s.which==DEVICE_CHANGED)) return KUI_STORAGE_SCIF;
    return s.which==IDE?KUI_STORAGE_IDE:KUI_STORAGE_SCI;
}
unsigned kui_storage_active(void) {return kui_storage_selected();}
bool kui_sci_sd_faulted(void) {
    return s.disconnects && (s.which==OLD_RELEASE || s.which==OLD_STOP_RELEASE);
}
const char *kui_sci_sd_release_problem(void) {return "legacy release";}
bool kui_sci2_active(void) {return s.native || s.which==ACTIVE;}
bool kui_sci2_quarantined(void) {return s.which==QUARANTINE;}
bool kui_sci2_discover(struct kui_vmu_sd_identity *id) {
    assert(!s.legacy && !s.native && !s.connects && !s.discoveries);
    assert(!kui_sci2_expected_card() && (s.which==OK || s.which>=NO_CARD));
    ++s.discoveries;
    if(s.which==NO_CARD) return false;
    s.native=true;
    *id=card();
    const struct kui_media_ops raw={.blocks=capacity,.read=read_blocks};
    uint8_t first[512];
    struct kui_volume view;
    assert(!read_blocks(NULL,0,1,first) && kui_select_volume(first,id->sectors,&view));
    assert(view.start==s.start && view.count==VOLUME-(s.which==TRUNCATED));
    assert(kui_media_boot_view(&raw,&view));
    return true;
}
bool kui_sci2_card_identity(struct kui_vmu_sd_identity *id) {
    assert(s.native && !s.legacy);
    ++s.new_ids;*id=card();
    if(s.which==NEW_SWAP) id->cid[15]^=1;
    return s.which!=NEW_MISSING;
}
bool kui_sci2_close(void) {
    assert(s.native && !s.legacy && !s.mounted && !s.closes);
    kui_media_set(NULL);
    ++s.closes;s.native=false;
    return s.which!=NEW_RELEASE && s.which!=NEW_STOP_RELEASE && s.which!=NEW_SHORT;
}
void kui_sd_set_params(unsigned transport,bool crc) {
    assert(crc && !s.native && !s.legacy);
    assert(transport==KUI_STORAGE_AUTO || transport==KUI_STORAGE_SCI);
    s.request=transport;
}
bool kui_sd_connect(void) {
    assert(!s.native && !s.legacy && !s.mounted && s.request==KUI_STORAGE_SCI);
    assert(s.closes==1u && !s.connects && !kui_sci2_storage_blocked());
    ++s.connects;
    if(s.which==OLD_OPEN) return false;
    const struct kui_media_ops ops={.blocks=capacity,.read=read_blocks,.write=no_write,.sync=no_sync};
    s.legacy=true;
    kui_media_set(&ops);
    return true;
}
void kui_sd_disconnect(void) {
    assert(!s.native && (s.legacy || s.which==OLD_OPEN) && !s.disconnects);
    s.legacy=false;++s.disconnects;
    kui_media_set(NULL);
}
bool kui_sd_card_identity(struct kui_vmu_sd_identity *id) {
    assert(s.legacy && !s.native);
    ++s.old_ids;*id=card();
    if(s.which==SWAP || (s.which==OLD_SWAP_AFTER && s.old_reads)) id->cid[15]^=1;
    if(s.which==SIZE) id->sectors++;
    if(s.which==ADDRESS) id->high_capacity=!id->high_capacity;
    return s.which!=OLD_MISSING;
}

static void check(enum trial which,unsigned offset) {
    s.which=which;s.start=offset;s.blocks=VOLUME+offset+(offset?8u:0u);
    /* Leave the filesystem intact. Shrink just the whole-card capacity or,
     * for partitioned cards, just the MBR extent by a single sector. */
    if(which==TRUNCATED && !offset) --s.blocks;
    s.request=KUI_STORAGE_AUTO;
    s.stop=which==CANCEL_BEFORE;
    struct kui_sci2_check result;
    memset(&result,0x5a,sizeof(result));
    bool passed=kui_sci2_check_card(&result);
    assert(passed==(which==OK) && result.passed==passed && result.message && *result.message);
    assert(!s.mounted && !s.native && !s.legacy && !kui_sci2_expected_card());
    assert(s.request==KUI_STORAGE_AUTO && (disk_status(0)&STA_NOINIT));
    if(passed) {
        uint8_t sample[N*512];
        assert(pread(image,sample,sizeof(sample),0)==(ssize_t)sizeof(sample));
        assert(result.crc==kui_crc32(0,sample,sizeof(sample)));
        assert(result.start==offset && result.count==VOLUME && result.sectors==s.blocks);
        assert(result.exfat==exfat && result.partitioned==(offset!=0));
        assert(s.new_reads==1 && s.old_reads==1 && s.new_ids && s.old_ids>=2);
        assert(s.closes==1 && s.disconnects==1 && !kui_sci2_storage_blocked());
        assert(!result.halted && !result.stopped);
        return;
    }
    if(which<NO_CARD) assert(!s.discoveries && !s.connects);
    else {
        assert(s.discoveries==1);
        assert(s.closes==(which!=NO_CARD));
        assert(s.connects==(which>=OLD_OPEN));
        assert(s.disconnects==(which>=OLD_OPEN));
    }
    if(which==CANCEL_BEFORE || which==NEW_STOP || which==OLD_STOP)
        assert(result.stopped && !result.halted && !kui_sci2_storage_blocked());
    if(which==TRUNCATED)
        assert(s.fs_ok && !result.stopped && !s.old_reads && !s.connects);
    if(which==QUARANTINE || which==NEW_MISSING || which==NEW_SWAP || which==UNMOUNT ||
       which==NEW_RELEASE || which==NEW_STOP_RELEASE || (which>=OLD_OPEN && which!=OLD_STOP)) {
        assert(!result.stopped && result.halted && kui_sci2_storage_blocked());
        /* A repeated diagnostic or log attempt cannot clear quarantine. */
        kui_sci2_reset_failure();
        assert(kui_sci2_storage_blocked() && *kui_sci2_failure());
        assert(!kui_sci2_check_card(&result) && result.halted);
    }
}
int main(int argc,char **argv) {
    assert(argc==3 && (!strcmp(argv[1],"fat32") || !strcmp(argv[1],"exfat")));
    exfat=!strcmp(argv[1],"exfat");
    image=open(argv[2],O_RDONLY);
    assert(image>=0 && lseek(image,0,SEEK_END)==VOLUME*512u);
    unsigned runs=0;
    /* Each child gets a new boot. There is deliberately no public API for
     * clearing the real gate's power-off latch between fault scenarios. */
    for(unsigned layout=0;layout<2;layout++) for(enum trial t=OK;t<END;t++) {
        if(!layout && (t==START || t==COUNT)) continue;
        pid_t pid=fork();assert(pid>=0);
        if(!pid) {check(t,layout?OFFSET:0u);_exit(0);}
        int status;
        assert(waitpid(pid,&status,0)==pid);
        if(!WIFEXITED(status) || WEXITSTATUS(status)) {
            fprintf(stderr,"Failed trial %u on %s layout %u\n",t,argv[1],layout);return 1;
        }
        ++runs;
    }
    assert(close(image)==0);
    printf("PASS SCI2 card comparison on %s, %u cases, whole-volume and MBR, no writes\n",argv[1],runs);
    return 0;
}
