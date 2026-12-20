/* SPDX-License-Identifier: GPL-3.0-only */
/* Reuse the simulated SH-4, real FatFs images and process-per-fault runner.
 * The boot adapter supplies the actual routing and error hooks here. */
#define main native_main
#define kui_sci_audit_idle fake_idle
#define kui_sci_native_try_ide fake_ide
#define kui_sci_native_detected fake_detected
#define kui_sci_native_select fake_select
#define kui_sci_native_error fake_error
#define sci2_read_stream native_stream
#include "test_sci2_native.c"
#undef sci2_read_stream
#undef kui_sci_native_error
#undef kui_sci_native_select
#undef kui_sci_native_detected
#undef kui_sci_native_try_ide
#undef kui_sci_audit_idle
#undef main
#include "boot_storage.h"

/* No music worker on CD. The shared GUI fake expects an RX marker while
 * reading full-width bursts. Supply that marker only inside the double. */
enum sci2_result sci2_read_stream(struct sci2_reader *r,struct sci2_card *c,
                                  uint32_t lba,uint32_t n,void *p) {
    assert(!s.rx);
    s.rx=r->burst_blocks==15;
    enum sci2_result result=native_stream(r,c,lba,n,p);
    s.rx=false;
    return result;
}

static void released(bool halted) {
    assert(!s.port && !s.alt && !s.transfer && !s.rx && !s.mounted && s.opens==s.closes);
    assert(!kui_sci2_active() && (disk_status(0)&STA_NOINIT));
    /* Clear external drive conditions before checking the power-off latch. */
    s.busy=false;s.fault=OK;
    assert(kui_boot_storage_halted()==halted);
    if(halted) {
        unsigned opens=s.opens;
        struct kui_media_ops raw;
        kui_sci2_reset_failure();
        assert(*kui_sci2_failure() && !kui_boot_sci_open(true,&raw));
        assert(!kui_boot_sci_open(false,NULL) && s.opens==opens);
    }
}

static void raw_case(enum job job,enum fault f,unsigned offset) {
    s.job=job;s.fault=f;s.start=offset;
    struct kui_media_ops raw;
    bool opened=kui_boot_sci_open(true,&raw);
    if(f==PENDING || f==RESET || f==NO_CARD || f==NO_ID || f==SAMPLE_SWAP) {
        assert(!opened && !raw.read && !raw.blocks && !raw.write && !raw.sync);
        if(f==PENDING || f==RESET) assert(!s.opens);
        released(f!=NO_CARD); /* AUTO may skip an absent adapter. */
        return;
    }
    assert(opened && s.opens==1 && s.port && !kui_sci2_writable() && !s.mounted);
    assert(raw.blocks && raw.blocks(raw.ctx)==VOLUME+offset && raw.read && !raw.write && !raw.sync);
    struct kui_media_ops nested;
    assert(!kui_boot_sci_open(true,&nested) && !kui_boot_sci_open(false,NULL));
    assert(!nested.read && s.opens==1 && !kui_boot_storage_halted());
    s.caller=true;
    uint8_t buf[512];
    if(f==BAD_FS) {
        /* Boot image discovery also handles non-FatFs volumes. An invalid
         * BPB must not prevent access to physical sectors or force a mount. */
        memset(buf,0xff,sizeof(buf));
        assert(!raw.read(raw.ctx,offset,1,buf) && !buf[510] && !buf[511]);
        assert(disk_status(0)&STA_NOINIT);
        kui_boot_sci_close();
        assert(!s.writes && !s.syncs);
        released(false);
        return;
    }
    struct kui_volume view;
    assert(!raw.read(raw.ctx,0,1,buf));
    assert(kui_select_volume(buf,VOLUME+offset,&view) && view.start==offset && view.count==VOLUME);
    assert(kui_media_boot_view(&raw,&view));
    FATFS fs;
    assert(f_mount(&fs,"0:",1)==FR_OK && disk_initialize(0)==STA_PROTECT);
    assert(disk_write(0,buf,SCRATCH,1)==RES_WRPRT && disk_ioctl(0,CTRL_SYNC,NULL)==RES_OK);
    if(f==LIVE_READ) {
        assert(disk_read(0,buf,SCRATCH,1)==RES_ERROR);
        assert(raw.read(raw.ctx,offset,1,buf));
    }
    s.dismount=true;
    assert(f_mount(NULL,"0:",0)==FR_OK);
    kui_media_set(NULL);
    kui_boot_sci_close();
    assert(!s.syncs && !s.writes && !s.bounded && !s.stream);
    if(f==RELEASE || f==PENDING_RELEASE) assert(kui_sci2_quarantined());
    assert(raw.read(raw.ctx,offset,1,buf)); /* The old handle no longer owns the bus. */
    if(f==SWAP || f==CAPACITY || f==ADDRESS) {
        /* Each new raw discovery is internally consistent. The boot pin
         * must reject replacement between lookups, including equal sizes. */
        assert(!kui_boot_storage_halted() && !kui_boot_sci_open(true,&raw));
        assert(s.opens==2 && !raw.read && !raw.blocks);
    }
    released(f!=OK);
}

static void mounted_case(enum job job,enum fault f,unsigned offset) {
    s.job=job;s.fault=f;s.start=offset;
    s.stop=f==STOP_HELD;
    bool config=job==BROWSE;
    kui_boot_config_read(config);
    bool opened=kui_boot_sci_open(false,NULL);
    if(KUI_BOOT_READONLY) {
        assert(!opened && !s.opens && !s.syncs && !s.writes);
        released(false);
        return;
    }
    if(f>=STOP_HELD && f<=STOP_PROMOTE) {
        assert(!opened && !s.writes && s.stop);
        released(false);
        return;
    }
    if(f!=OK && f<LIVE_SWAP) {
        assert(!opened && !s.writes && !s.syncs);
        if(f==RESET || f==PENDING || f==NO_RAM) assert(!s.opens);
        if(f==SAMPLE_CLOSE) assert(kui_sci2_quarantined());
        released(true);
        return;
    }
    assert(opened && s.opens==2 && s.bounded==1 && s.stream==1);
    assert(s.port && kui_sci2_writable()==!config && !s.mounted && !s.syncs && !s.writes);
    s.caller=true;
    FATFS fs;
    uint8_t buf[512]={0xb5};
    assert(f_mount(&fs,"0:",1)==FR_OK && disk_initialize(0)==(config?STA_PROTECT:0));
    if(config) {
        assert(disk_write(0,buf,SCRATCH,1)==RES_WRPRT);
    } else if(f==LIVE_READ) {
        assert(disk_read(0,buf,SCRATCH,1)==RES_ERROR);
    } else if(f==FIRST_WRITE || f==LIVE_SWAP || f==LIVE_WRITE) {
        s.writing=true;
        assert(disk_write(0,buf,SCRATCH,1)==RES_ERROR && s.writes==(f==LIVE_WRITE));
    } else {
        assert(disk_write(0,buf,SCRATCH,1)==RES_OK && s.writes==1);
        if(f==VMU_WRITE) {
            /* A different card must never receive the second write. */
            buf[0]=0;
            assert(disk_write(0,buf,SCRATCH,1)==RES_ERROR && s.writes==1 && s.scratch[0]==0xb5);
        } else {
            memset(buf,0,sizeof(buf));
            assert(disk_read(0,buf,SCRATCH,1)==RES_OK && buf[0]==0xb5);
        }
    }
    s.dismount=true;
    kui_boot_sci_close();
    if(config) assert(!s.writes && !s.syncs);
    if(!config && (f==OK || f==SYNC || f==SYNC_SWAP)) assert(s.syncs==1);
    if(f==PENDING_CLOSE || f==PENDING_RELEASE) assert(s.busy && !s.syncs);
    if(f==RELEASE || f==PENDING_RELEASE) assert(kui_sci2_quarantined());
    if(config) {
        /* Both passes agree individually. Recheck the pin and MBR extent
         * from config before allowing a measurement or report write. */
        assert(!kui_boot_storage_halted());
        s.next=EDIT;
        kui_boot_config_read(false);
        assert(kui_boot_sci_open(false,NULL)==(f==OK));
        assert(s.opens==4 && !s.writes && !s.syncs);
        if(f==OK) {
            s.caller=true;
            assert(f_mount(&fs,"0:",1)==FR_OK && disk_initialize(0)==0);
            assert(disk_write(0,buf,SCRATCH,1)==RES_OK && s.writes==1);
            kui_boot_sci_close();
            assert(s.syncs==1);
        }
    }
    released(f!=OK);
}

int main(int argc,char **argv) {
    assert(argc==3 && (!strcmp(argv[1],"fat32") || !strcmp(argv[1],"exfat")));
    exfat=!strcmp(argv[1],"exfat");
    image=open(argv[2],O_RDONLY);
    assert(image>=0 && lseek(image,0,SEEK_END)==VOLUME*512u);
    const enum fault raw[]={OK,PENDING,RESET,NO_CARD,NO_ID,BAD_FS,SAMPLE_SWAP,SWAP,CAPACITY,ADDRESS,
        LIVE_SWAP,LIVE_READ,RELEASE,PENDING_CLOSE,PENDING_RELEASE};
    const enum fault config[]={OK,HISTORY_SWAP,MOVED};
    const enum fault normal[]={OK,STOP_HELD,STOP_FIRST,STOP_SECOND,STOP_PROMOTE,PENDING,RESET,NO_RAM,NO_CARD,NO_ID,BAD_FS,TOO_SHORT,BAD_SAMPLE,
        SAMPLE_CRC,SAMPLE_CLOSE,SAMPLE_SWAP,REOPEN_FAIL,CAPACITY,ADDRESS,SWAP,PARTITION,LAST_BYTE,
        STREAM_CRC,PROMOTE,LIVE_SWAP,LIVE_READ,LIVE_WRITE,FIRST_WRITE,VMU_WRITE,SYNC,SYNC_SWAP,
        UNMOUNT,RELEASE,PENDING_CLOSE,PENDING_RELEASE};
    unsigned cases=0;
    for(unsigned layout=0;layout<2;layout++) {
        for(size_t i=0;i<sizeof(raw)/sizeof(*raw);i++) {
            if(!run_case(argv[1],VERIFY_PASS,raw[i],layout,raw_case)) return 1;
            ++cases;
        }
        for(size_t i=0;i<sizeof(config)/sizeof(*config);i++) {
            if((KUI_BOOT_READONLY && config[i]!=OK) || (!layout && config[i]==MOVED)) continue;
            if(!run_case(argv[1],BROWSE,config[i],layout,mounted_case)) return 1;
            ++cases;
        }
        for(size_t i=0;i<sizeof(normal)/sizeof(*normal);i++) {
            if(KUI_BOOT_READONLY && normal[i]!=OK) continue;
            if(!layout && (normal[i]==PARTITION || normal[i]==PROMOTE)) continue;
            if(!run_case(argv[1],EDIT,normal[i],layout,mounted_case)) return 1;
            ++cases;
        }
    }
    struct kui_media_ops bad;
    assert(!kui_boot_sci_open(true,NULL) && !kui_boot_sci_open(false,&bad) && !s.opens);
    kui_boot_storage_halt();
    released(true);
    assert(!close(image));
    printf("PASS SCI2 CD boot %s on %s, %u isolated cases, whole-volume and MBR\n",
           KUI_BOOT_READONLY?"RO":"RW",argv[1],cases);
    return 0;
}
