/* SPDX-License-Identifier: GPL-3.0-only */
#include "platform.h"
#include "kui/media.h"
#include "kui/storage_policy.h"
#include "kui/storage_error.h"
#include "kui/ata.h"
#include "boot_storage.h"
#include <string.h>
#include <dc/sd.h>
#include <kos/sem.h>
#include <kos/thread.h>
#include <kos/timer.h>

/* Standalone CD and Card tools adapter. SCIF and IDE retain their
 * platform transports. SCI belongs exclusively to boot_storage.c.
 * No VMU proof, networking, reader or legacy SD bus is linked here. */
static unsigned requested=KUI_STORAGE_AUTO,selected=KUI_STORAGE_AUTO,active=KUI_STORAGE_AUTO;
static bool check_crc=true,connected,sci_detected,boot_from_card;
#if !KUI_BOOT_READONLY
static bool write_attempted;
static bool boot_protected;
#endif
static struct kui_ata ata;
static struct kui_ata_bus ata_bus;
static struct kui_storage_errors storage_errors;
#if KUI_BOOT5
/* Boot disc 5: a failed read in a reading session on the serial adapter
 * ends that session; the caller starts the card again. IDE keeps the halt. */
static bool reading,scif_read_failed;
static unsigned open_transport=KUI_STORAGE_AUTO;
#endif
/* Must remain initialized data in the loadable payload, not BSS. */
static volatile struct kui_storage_boot_marker boot_marker=KUI_STORAGE_BOOT_INITIALIZER;
extern semaphore_t _g1_ata_sem;

void kui_storage_errors_reset(void) {storage_errors=(struct kui_storage_errors){0};}
void kui_storage_errors_get(struct kui_storage_errors *out) {if(out) *out=storage_errors;}
static void increment(uint32_t *value) {if(*value<UINT32_MAX) ++*value;}
static int failed(enum kui_storage_error_operation operation,
                  enum kui_storage_error_result result,unsigned transport,
                  uint32_t block,uint32_t count) {
    increment(&storage_errors.total);
    switch(operation) {
        case KUI_STORAGE_ERROR_READ:increment(&storage_errors.read_errors);break;
        case KUI_STORAGE_ERROR_WRITE:increment(&storage_errors.write_errors);break;
        case KUI_STORAGE_ERROR_SYNC:increment(&storage_errors.sync_errors);break;
        case KUI_STORAGE_ERROR_INIT:increment(&storage_errors.init_errors);break;
        default:break;
    }
    switch(result) {
        case KUI_STORAGE_ERROR_TIMEOUT:increment(&storage_errors.timeout_errors);break;
        case KUI_STORAGE_ERROR_CRC:increment(&storage_errors.crc_errors);break;
        case KUI_STORAGE_ERROR_REJECTED:increment(&storage_errors.rejected_errors);break;
        default:increment(&storage_errors.io_errors);break;
    }
    storage_errors.last_operation=operation;storage_errors.last_result=result;
    storage_errors.last_transport=transport;
    storage_errors.last_lba=block;storage_errors.last_count=count;
#if KUI_BOOT5
    if(reading && transport==KUI_STORAGE_SCIF && operation==KUI_STORAGE_ERROR_READ) {
        scif_read_failed=true;
        return -1;
    }
#endif
    /* Only SCIF and ATA errors arrive here. A failed transfer or a stuck
     * ATA device cannot be safely retried on the next AUTO candidate. */
    if(operation!=KUI_STORAGE_ERROR_INIT || result==KUI_STORAGE_ERROR_TIMEOUT)
        kui_boot_storage_halt();
    return -1;
}
static int ata_failed(enum kui_storage_error_operation operation,uint32_t block,uint32_t count) {
    if(ata.error==KUI_ATA_INVALID || ata.error==KUI_ATA_RANGE ||
       ata.error==KUI_ATA_BUSY) return -1;
    return failed(operation,ata.error==KUI_ATA_TIMEOUT?KUI_STORAGE_ERROR_TIMEOUT:
        KUI_STORAGE_ERROR_IO,KUI_STORAGE_IDE,block,count);
}

const char *kui_storage_name(unsigned transport) {
    switch(transport) {
        case KUI_STORAGE_SCIF:return "SCIF SD";
        case KUI_STORAGE_SCI:return "SCI2 SD";
        case KUI_STORAGE_IDE:return "IDE/CF";
        default:return "automatic storage";
    }
}
unsigned kui_storage_active(void) {return active;}
unsigned kui_storage_selected(void) {return selected;}
unsigned kui_sd_active_sci(void) {return active;}
bool kui_storage_sci_reserved(void) {
    /* A recognized SD card with an invalid filesystem still occupies these
     * pins. Do not send W5500 register commands to it after a failed mount. */
    return sci_detected || selected==KUI_STORAGE_SCI || (connected && active==KUI_STORAGE_SCI);
}
void kui_storage_boot_begin(void) {
    unsigned hint=kui_storage_boot_transport(&boot_marker);
    boot_from_card=hint<KUI_STORAGE_AUTO;
    if(hint<KUI_STORAGE_AUTO) selected=hint;
    boot_marker.transport=KUI_STORAGE_AUTO;
    boot_marker.inverse=~(uint32_t)KUI_STORAGE_AUTO;
}
bool kui_storage_boot_from_card(void) {return boot_from_card;}
void kui_sd_set_params(unsigned transport,bool crc) {
    if(connected) return;
    /* An invalid diagnostic request must never become an AUTO write. */
    requested=transport;
    (void)crc;
    check_crc=true;
}
static uint64_t now_us(void *ctx) {(void)ctx;return timer_us_gettime64();}
static void pause_ata(void *ctx) {(void)ctx;thd_pass();}
static bool ata_lock(void) {
    /* K-UI's BIOS DMA bypasses KOS's semaphore; reject it independently.
     * Captures into IDE complete each GD DMA before starting an ATA write. */
    if(kui_disc_read_pending(NULL)) return false;
    if(sem_wait_timed(&_g1_ata_sem,100)) return false;
    if(kui_disc_read_pending(NULL)) {sem_signal(&_g1_ata_sem);return false;}
    return true;
}
static uint64_t blocks(void *ctx) {
    (void)ctx;
    if(!connected || kui_boot_storage_halted() || active==KUI_STORAGE_SCI) return 0;
    if(active==KUI_STORAGE_IDE) return ata.ready?ata.sectors:0;
    uint64_t bytes=sd_get_size();return bytes==UINT64_MAX?0:bytes/512;
}
static bool valid_count(size_t count) {
    /* Pointer advancement must fit on SH-4; the protocol count is also
     * 32-bit when this adapter is compiled on a wider host. */
    if(!count || count>SIZE_MAX/512u) return false;
#if SIZE_MAX > UINT32_MAX
    if(count>UINT32_MAX) return false;
#endif
    return true;
}
static int read_blocks(void *ctx,uint32_t block,size_t count,uint8_t *data) {
    (void)ctx;
    if(!connected || !data || !valid_count(count)) return -1;
    if(kui_boot_storage_halted()) return -1;
#if KUI_BOOT5
    if(scif_read_failed) return -1;
#endif
    if(active==KUI_STORAGE_SCIF) {
        int result=sd_read_blocks(block,count,data);
        if(result) (void)failed(KUI_STORAGE_ERROR_READ,KUI_STORAGE_ERROR_IO,
            active,block,(uint32_t)count);
        return result;
    }
    if(active==KUI_STORAGE_IDE) {
        if(!ata_lock()) return -1;
        bool ok=kui_ata_read(&ata,block,(uint32_t)count,data);
        sem_signal(&_g1_ata_sem);
        return ok?0:ata_failed(KUI_STORAGE_ERROR_READ,block,(uint32_t)count);
    }
    return -1; /* SCI2 owns its own callbacks. */
}
#if !KUI_BOOT_READONLY
static int write_blocks(void *ctx,uint32_t block,size_t count,const uint8_t *data) {
    (void)ctx;
    if(!connected || !data || !valid_count(count)) return -1;
    if(boot_protected || active==KUI_STORAGE_SCI || kui_boot_storage_halted()) return -1;
    /* A failed request can still have modified earlier sectors. */
    write_attempted=true;
    if(active==KUI_STORAGE_SCIF) {
        int result=sd_write_blocks(block,count,data);
        if(result) (void)failed(KUI_STORAGE_ERROR_WRITE,KUI_STORAGE_ERROR_IO,
            active,block,(uint32_t)count);
        return result;
    }
    if(!ata_lock()) return -1;
    bool ok=kui_ata_write(&ata,block,(uint32_t)count,data);
    sem_signal(&_g1_ata_sem);
    return ok?0:ata_failed(KUI_STORAGE_ERROR_WRITE,block,(uint32_t)count);
}
static int sync_card(void *ctx) {
    (void)ctx;
    if(!connected) return -1;
    if(boot_protected || active==KUI_STORAGE_SCI || kui_boot_storage_halted()) return -1;
    if(active==KUI_STORAGE_IDE) {
        if(!ata_lock()) return -1;
        bool ok=kui_ata_sync(&ata);sem_signal(&_g1_ata_sem);
        return ok?0:ata_failed(KUI_STORAGE_ERROR_SYNC,0,0);
    }
    uint8_t sector[512];
    /* KOS's fresh read waits for the preceding write's busy phase. */
    int result=sd_read_blocks(0,1,sector);
    if(result) (void)failed(KUI_STORAGE_ERROR_SYNC,KUI_STORAGE_ERROR_IO,active,0,0);
    return result;
}
#endif
void kui_sd_disconnect(void) {
    if(!connected) return;
    if(active==KUI_STORAGE_SCI) {
        /* Native close owns the unmount and live identity check. */
        kui_boot_sci_close();
        kui_media_set(NULL);
        connected=false;
        return;
    }
    kui_media_set(NULL);
    if(active==KUI_STORAGE_SCIF) sd_shutdown();
    else {
#if !KUI_BOOT_READONLY
        if(write_attempted && ata.ready && sync_card(NULL)) {
            kui_boot_storage_halt();
            kui_log("IDE/CF final sync failed; do not remove the device yet");
        }
#endif
        kui_ata_shutdown(&ata);
    }
    connected=false;
}
static bool open_device(unsigned transport) {
    bool ok=false;
    if(transport==KUI_STORAGE_SCIF) {
        sd_init_params_t params={SD_IF_SCIF,check_crc};
        ok=sd_init_ex(&params)==0;
        if(!ok) (void)failed(KUI_STORAGE_ERROR_INIT,KUI_STORAGE_ERROR_IO,transport,0,0);
    } else if(transport==KUI_STORAGE_IDE && ata_lock()) {
        ata_bus=*kui_ata_native_bus();ata_bus.now_us=now_us;ata_bus.pause=pause_ata;
        ok=kui_ata_init(&ata,&ata_bus);sem_signal(&_g1_ata_sem);
        if(!ok) (void)ata_failed(KUI_STORAGE_ERROR_INIT,0,0);
        if(!ok) kui_log("IDE/CF initialization failed: ATA=%u",(unsigned)ata.error);
    }
    if(!ok) return false;
    active=transport;connected=true;
#if !KUI_BOOT_READONLY
    write_attempted=false;
#endif
    return true;
}
/* A boot probe never publishes a writable filesystem, even on a build
 * with diagnostics. boot_image owns the whole-card partition decision. */
static bool boot_open(unsigned transport,struct kui_media_ops *raw) {
#if KUI_BOOT5
    open_transport=transport;
    if(!connected) {reading=raw!=NULL;scif_read_failed=false;}
#endif
    if(connected || transport>=KUI_STORAGE_AUTO || kui_boot_storage_halted()) return false;
#if KUI_BOOT_READONLY
    if(!raw) return false;
#else
    boot_protected=raw || kui_boot_reading_config();
#endif
    kui_media_set(NULL);
    if(transport==KUI_STORAGE_SCI) {
        if(!kui_boot_sci_open(raw!=NULL,raw)) return false;
        active=transport;connected=true;sci_detected=true;
        if(raw && (!raw->blocks || !raw->read || raw->write || raw->sync)) {
            kui_sd_disconnect();
            return false;
        }
    } else {
        if(!open_device(transport)) return false;
        struct kui_media_ops ops={.blocks=blocks,.read=read_blocks};
        if(raw) *raw=ops;
#if !KUI_BOOT_READONLY
        else if(boot_protected) {
            /* Config uses the single-volume policy of the write path,
             * with protection latched even after the caller clears its flag. */
            uint8_t sector[512];
            struct kui_volume volume;
            if(read_blocks(NULL,0,1,sector) ||
               !kui_select_volume(sector,blocks(NULL),&volume) ||
               !kui_media_boot_view(&ops,&volume)) {
                kui_sd_disconnect();
                return false;
            }
        }
        else {
            ops.write=write_blocks;ops.sync=sync_card;
            kui_media_set(&ops);
        }
#endif
    }
    if(!kui_boot_storage_halted()) return true;
    kui_sd_disconnect();
    return false;
}

bool kui_boot_read_open(unsigned transport,struct kui_media_ops *raw) {
    if(!raw) return false;
    *raw=(struct kui_media_ops){0};
    if(boot_open(transport,raw)) return true;
    *raw=(struct kui_media_ops){0};
    return false;
}

#if KUI_BOOT5
enum kui_boot_fault kui_boot_read_open_fault(void) {
    if(kui_boot_storage_halted()) return KUI_BOOT_FAULT_HALTED;
    return open_transport==KUI_STORAGE_SCI?kui_boot_sci_open_fault():KUI_BOOT_FAULT_NO_DEVICE;
}
enum kui_boot_fault kui_boot_read_close(void) {
    bool card_port=connected && active==KUI_STORAGE_SCI,failed_read=scif_read_failed;
    kui_sd_disconnect();
    scif_read_failed=false;
    if(kui_boot_storage_halted()) return KUI_BOOT_FAULT_HALTED;
    if(card_port) return kui_boot_sci_end_fault();
    return failed_read?KUI_BOOT_FAULT_READ:KUI_BOOT_FAULT_NONE;
}

#endif
bool kui_sd_connect(void) {
#if KUI_BOOT_READONLY
    return false;
#else
    /* Diagnostics pin the confirmed source for configuration, test and
     * report. Never interpret an SCI2 refusal as permission to write IDE. */
    if(connected || kui_boot_storage_halted()) return false;
    unsigned target=requested;
    if(target>=KUI_STORAGE_AUTO) {
        kui_log("Choose a storage device before running diagnostics.");
        return false;
    }
    if(!boot_open(target,NULL)) {
        kui_log("Storage unavailable: %s; no device switch",kui_storage_name(target));
        return false;
    }
    selected=active;
    kui_log("Storage: %s",kui_storage_name(active));
    return true;
#endif
}

#if !KUI_BOOT_READONLY
/* Reopen protected, after the writer and its filesystem cache are gone.
 * Never resave, repair or remove a file on a failed check. */
bool kui_boot_verify_report(const char *path,const char *data,size_t bytes) {
    if(!path || !data || !bytes || kui_boot_storage_halted() || kui_cancelled()) return false;
    kui_boot_config_read(true);
    bool opened=kui_sd_connect();
    kui_boot_config_read(false);
    if(!opened) return false;
    FATFS fs;
    FIL file;
    bool ok=kui_mount(&fs,kui_log) && f_open(&file,path,FA_READ)==FR_OK;
    if(ok) {
        uint8_t block[1024];
        ok=f_size(&file)==bytes;
        for(size_t i=0;ok && i<bytes;) {
            UINT n=bytes-i>sizeof(block)?sizeof(block):(UINT)(bytes-i),got=0;
            ok=!kui_cancelled() && f_read(&file,block,n,&got)==FR_OK &&
                got==n && !memcmp(block,data+i,n);
            i+=n;
        }
        if(f_close(&file)!=FR_OK) ok=false;
    }
    if(f_mount(NULL,"0:",0)!=FR_OK) kui_boot_storage_halt();
    kui_sd_disconnect();
    if(!ok && !kui_cancelled()) kui_boot_storage_halt();
    return ok && !kui_boot_storage_halted();
}
#endif
