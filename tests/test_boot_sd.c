/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the actual boot adapter and FatFs disk layer. Include the adapter
 * here to exercise the same initialized marker a previous boot stage patches.
 * Only the physical transports and the SCI2 session owner are simulated. */
#include "../src/dreamcast/boot_sd.c"
#include "diskio.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { SECTORS=131072 };
static bool config,halted,drive_pending,fail_scif,fail_sci,fail_io;
static unsigned opens[KUI_STORAGE_AUTO],closes[KUI_STORAGE_AUTO],writes;
static struct kui_ata_bus ata_io;
semaphore_t _g1_ata_sem;

void kui_log(const char *fmt,...) {(void)fmt;}
bool kui_disc_read_pending(void *ctx) {(void)ctx;return drive_pending;}
void kui_boot_storage_halt(void) {halted=true;}
bool kui_boot_storage_halted(void) {
    if(drive_pending) kui_boot_storage_halt();
    return halted;
}
void kui_boot_config_read(bool reading) {config=reading;}
bool kui_boot_reading_config(void) {return config;}
uint32_t kui_clock_fattime(void) {return 0;}
int sem_wait_timed(semaphore_t *s,unsigned timeout) {(void)s;(void)timeout;return 0;}
void sem_signal(semaphore_t *s) {(void)s;}
void thd_pass(void) {}
uint64_t timer_us_gettime64(void) {return 0;}

static int read_sector(uint8_t *p) {
    /* A single-volume FAT32 signature for the real volume selector. */
    memset(p,0,512);p[510]=0x55;p[511]=0xaa;p[12]=2;
    memcpy(p+82,"FAT32   ",8);
    return fail_io?-1:0;
}
int sd_init_ex(const sd_init_params_t *p) {
    assert(p->interface==SD_IF_SCIF && p->check_crc);
    ++opens[KUI_STORAGE_SCIF];
    return fail_scif?-1:0;
}
void sd_shutdown(void) {++closes[KUI_STORAGE_SCIF];}
uint64_t sd_get_size(void) {return SECTORS*512u;}
int sd_read_blocks(uint32_t b,size_t n,uint8_t *p) {
    assert(b<SECTORS && n==1);
    return read_sector(p);
}
const struct kui_ata_bus *kui_ata_native_bus(void) {return &ata_io;}
bool kui_ata_init(struct kui_ata *a,const struct kui_ata_bus *io) {
    assert(io);++opens[KUI_STORAGE_IDE];a->ready=true;a->sectors=SECTORS;
    return true;
}
void kui_ata_shutdown(struct kui_ata *a) {++closes[KUI_STORAGE_IDE];a->ready=false;}
bool kui_ata_read(struct kui_ata *a,uint64_t b,uint32_t n,void *p) {
    assert(a->ready && b<SECTORS && n==1);
    return !read_sector(p);
}
static uint64_t sci_blocks(void *ctx) {(void)ctx;return SECTORS;}
static int sci_read(void *ctx,uint32_t b,size_t n,uint8_t *p) {
    (void)ctx;assert(b<SECTORS && n==1);return read_sector(p);
}
/* The read-only target must also link without any of these backends. */
#if !KUI_BOOT_READONLY
int sd_write_blocks(uint32_t b,size_t n,const uint8_t *p) {
    assert(b<SECTORS && n==1 && p);++writes;return fail_io?-1:0;
}
bool kui_ata_write(struct kui_ata *a,uint64_t b,uint32_t n,const void *p) {
    assert(a->ready && b<SECTORS && n==1 && p);++writes;return !fail_io;
}
bool kui_ata_sync(struct kui_ata *a) {assert(a->ready);return !fail_io;}
static int sci_write(void *ctx,uint32_t b,size_t n,const uint8_t *p) {
    (void)ctx;assert(b<SECTORS && n==1 && p);++writes;return 0;
}
static int sci_sync(void *ctx) {(void)ctx;return 0;}
#endif
bool kui_boot_sci_open(bool raw,struct kui_media_ops *out) {
    assert(raw==!!out && !halted);
    ++opens[KUI_STORAGE_SCI];
    if(fail_sci) return false;
    struct kui_media_ops m={.blocks=sci_blocks,.read=sci_read};
    if(raw) {*out=m;return true;}
#if KUI_BOOT_READONLY
    assert(false);
    return false;
#else
    if(config) return kui_media_boot_view(&m,&(struct kui_volume){.count=SECTORS});
    m.write=sci_write;m.sync=sci_sync;
    kui_media_set(&m);
    return true;
#endif
}
void kui_boot_sci_close(void) {++closes[KUI_STORAGE_SCI];}

static void check_raw(void) {
    struct kui_media_ops raw={0};
    uint8_t sector[512]={0};
    assert(!kui_boot_read_open(KUI_STORAGE_AUTO,&raw));
    assert(!kui_boot_read_open(UINT32_MAX,&raw));
    assert(!kui_boot_read_open(KUI_STORAGE_SCI,NULL));
    for(unsigned id=0;id<KUI_STORAGE_AUTO;id++) {
        kui_sd_set_params(id,false);
        assert(kui_boot_read_open(id,&raw));
        assert(!raw.write && !raw.sync && raw.read && raw.blocks);
        assert(raw.blocks(raw.ctx)==SECTORS && !raw.read(raw.ctx,0,1,sector));
        assert(kui_storage_active()==id && kui_storage_selected()==KUI_STORAGE_AUTO);
        assert(!kui_sd_connect() && !kui_boot_read_open(KUI_STORAGE_SCIF,&raw));
        assert(disk_write(0,sector,0,1)!=RES_OK && !writes);
        kui_sd_disconnect();kui_sd_disconnect();
        assert(opens[id]==1 && closes[id]==1);
    }
}

static void check_diagnostics(void) {
    uint8_t sector[512]={0};
    for(unsigned id=0;id<KUI_STORAGE_AUTO;id++) {
        kui_sd_set_params(id,true);
        kui_boot_config_read(true);
        if(KUI_BOOT_READONLY) {
            assert(!kui_sd_connect() && opens[id]==1);
            kui_boot_config_read(false);
            assert(!kui_sd_connect() && opens[id]==1);
            continue;
        }
        assert(kui_sd_connect());
        /* bench.c clears the config flag immediately after open. The mounted
         * volume must stay protected until disconnect. */
        kui_boot_config_read(false);
        assert(kui_storage_active()==id && kui_storage_selected()==id);
        assert(disk_initialize(0)==STA_PROTECT);
        assert(disk_read(0,sector,0,1)==RES_OK);
        assert(disk_write(0,sector,0,1)==RES_WRPRT);
        assert(disk_ioctl(0,CTRL_SYNC,NULL)==RES_OK && writes==id);
        kui_sd_disconnect();
        kui_sd_set_params(KUI_STORAGE_AUTO,true);
        assert(!kui_sd_connect()); /* A remembered card is not confirmation. */
        kui_sd_set_params(id,true);
        assert(kui_sd_connect());
        assert(kui_storage_active()==id && kui_storage_selected()==id);
        assert(disk_initialize(0)==0);
        assert(disk_write(0,sector,0,1)==RES_OK && writes==id+1);
        kui_sd_disconnect();
        assert(opens[id]==3 && closes[id]==3);
    }
}

static void check_refusals(void) {
    const unsigned scif=opens[KUI_STORAGE_SCIF],ide=opens[KUI_STORAGE_IDE],sci=opens[KUI_STORAGE_SCI];
    kui_sd_set_params(UINT32_MAX,true);
    assert(!kui_sd_connect());
    assert(scif==opens[KUI_STORAGE_SCIF] && ide==opens[KUI_STORAGE_IDE] && sci==opens[KUI_STORAGE_SCI]);
    kui_sd_set_params(KUI_STORAGE_SCI,true);fail_sci=true;
    assert(!kui_sd_connect());
    assert(scif==opens[KUI_STORAGE_SCIF] && ide==opens[KUI_STORAGE_IDE]);
    fail_sci=false;fail_scif=true;
    kui_sd_set_params(KUI_STORAGE_SCIF,true);
    unsigned before=opens[KUI_STORAGE_SCI];
    assert(!kui_sd_connect() && ide==opens[KUI_STORAGE_IDE] && before==opens[KUI_STORAGE_SCI]);
    fail_scif=false;
    struct kui_media_ops raw;
    if(!KUI_BOOT_READONLY) {
        uint8_t sector[512]={0};
        assert(kui_sd_connect() && disk_initialize(0)==0);
        fail_io=true;
        assert(disk_write(0,sector,0,1)==RES_ERROR && halted);
        kui_sd_disconnect();
        assert(!kui_boot_read_open(KUI_STORAGE_IDE,&raw) && !kui_sd_connect());
        assert(ide==opens[KUI_STORAGE_IDE]);
        /* Simulate a fresh console for the independent GD ownership case. */
        halted=fail_io=false;
    }
    drive_pending=true;
    assert(!kui_boot_read_open(KUI_STORAGE_SCI,&raw) && !kui_sd_connect() && halted);
    assert(!raw.read && !raw.blocks && !raw.write && !raw.sync);
    assert(before==opens[KUI_STORAGE_SCI]);
}

#if !KUI_BOOT_READONLY
static char report_text[2101];
static unsigned readback_fault;
bool kui_cancelled(void) {return readback_fault==5;}
bool kui_mount(FATFS *fs,kui_log_fn log) {
    (void)fs;(void)log;
    assert(disk_initialize(0)==STA_PROTECT);
    return true;
}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    assert(!strcmp(path,"diagnostics.txt") && mode==FA_READ);
    file->obj.objsize=sizeof(report_text)-(readback_fault==2);
    file->fptr=0;
    return FR_OK;
}
FRESULT f_read(FIL *file,void *buf,UINT n,UINT *got) {
    assert(n && n<=1024 && file->fptr+n<=sizeof(report_text));
    memcpy(buf,report_text+file->fptr,n);
    file->fptr+=n;
    *got=n;
    if(file->fptr==sizeof(report_text)) {
        if(readback_fault==1) ((char *)buf)[n-1]^=1;
        if(readback_fault==3) --*got;
    }
    return FR_OK;
}
FRESULT f_close(FIL *file) {(void)file;return readback_fault==4?FR_DISK_ERR:FR_OK;}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE now) {
    assert(!fs && !strcmp(path,"0:") && !now);
    return readback_fault==6?FR_DISK_ERR:FR_OK;
}
static void check_report(void) {
    for(unsigned i=0;i<sizeof(report_text);++i) report_text[i]=(char)i;
    unsigned before=writes;
    kui_sd_set_params(KUI_STORAGE_SCIF,true);
    for(readback_fault=0;readback_fault<=6;++readback_fault) {
        assert(kui_boot_verify_report("diagnostics.txt",report_text,sizeof(report_text))==!readback_fault);
        assert(!connected && !config && writes==before);
        assert(halted==(readback_fault!=0 && readback_fault!=5));
        halted=false;
    }
}
#endif

int main(void) {
    kui_storage_boot_begin();
    assert(!kui_storage_boot_from_card() && !kui_sd_connect());
    check_raw();
    check_diagnostics();
#if !KUI_BOOT_READONLY
    check_report();
#endif
    check_refusals();
    boot_marker.transport=KUI_STORAGE_SCI;
    boot_marker.inverse=~(uint32_t)KUI_STORAGE_SCI;
    kui_storage_boot_begin();
    assert(kui_storage_boot_from_card() && kui_storage_selected()==KUI_STORAGE_SCI);
    assert(kui_storage_boot_transport(&boot_marker)==KUI_STORAGE_AUTO);
    printf("PASS boot adapter (read-only=%d): raw routes, pinning, write guards, faults, marker\n",
        KUI_BOOT_READONLY);
    return 0;
}
