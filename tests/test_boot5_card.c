/* SPDX-License-Identifier: GPL-3.0-only */
/* The card port of boot disc 5 (the KUI_BOOT5 parts of boot_storage.c and
 * sci2_session.c) on the simulated port and card of test_sci2_native.c: what
 * a session that only reads says when it is opened and when it ends, and
 * when the port may be used again. docs/boot-disc-plan.md 2.5. */
#define main native_main
#define kui_sci_audit_idle fake_idle
#define kui_sci_native_try_ide fake_ide
#define kui_sci_native_detected fake_detected
#define kui_sci_native_select fake_select
#define kui_sci_native_error fake_error
#define sci2_read_stream native_stream
#define sci2_sh4_close model_close
#include "test_sci2_native.c"
#undef sci2_sh4_close
#undef sci2_read_stream
#undef kui_sci_native_error
#undef kui_sci_native_select
#undef kui_sci_native_detected
#undef kui_sci_native_try_ide
#undef kui_sci_audit_idle
#undef main
#include "boot_storage.h"

enum sci2_result sci2_read_stream(struct sci2_reader *r,struct sci2_card *c,
                                  uint32_t lba,uint32_t n,void *p) {
    assert(!s.rx);
    s.rx=r->burst_blocks==15;
    enum sci2_result result=native_stream(r,c,lba,n,p);
    s.rx=false;
    return result;
}

/* The real port marks itself lost whenever it cannot be handed back
 * (sci2_sh4_close in src/experimental/sci2/sh4.c); the double only says no. */
bool sci2_sh4_close(struct sci2_sh4 *port) {
    bool handed_back=model_close(port);
    if(!handed_back) port->poisoned=true;
    return handed_back;
}

static struct kui_media_ops raw;
static uint8_t buf[512];
static bool open_raw(void) {
    bool opened=kui_boot_sci_open(true,&raw);
    assert(opened==(raw.read!=NULL) && !raw.write && !raw.sync);
    assert(opened==(kui_boot_sci_open_fault()==KUI_BOOT_FAULT_NONE));
    if(opened) {assert(s.port && !kui_sci2_writable());s.caller=true;}
    else assert(!s.port && !kui_sci2_active());
    return opened;
}
static enum kui_boot_fault end(void) {
    s.dismount=true;
    kui_boot_sci_close();
    assert(!s.port && !kui_sci2_active() && !s.writes && !s.syncs && s.opens==s.closes);
    assert(raw.read(raw.ctx,0,1,buf));          /* the old handle no longer owns the port */
    return kui_boot_sci_end_fault();
}
/* What every case ends on: the port at rest and usable, or lost for good. */
static void usable(bool yes) {
    s.busy=false;s.fault=OK;
    assert(kui_boot_storage_halted()==!yes);
    unsigned opens=s.opens;
    if(yes) {
        assert(open_raw() && s.opens==opens+1u && !raw.read(raw.ctx,s.start,1,buf));
        assert(end()==KUI_BOOT_FAULT_NONE && !kui_boot_storage_halted());
    } else {
        assert(!open_raw() && s.opens==opens && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_HALTED);
        assert(!kui_boot_card_forget() || !kui_boot_sci_open(true,&raw));
    }
}

static void card_case(enum job job,enum fault f,unsigned offset) {
    s.job=job;s.fault=f;s.start=offset;
    switch(f) {
    case OK:
        /* Two sound sessions on one card; nothing is latched between them. */
        assert(open_raw() && !raw.read(raw.ctx,offset,1,buf) && end()==KUI_BOOT_FAULT_NONE);
        assert(open_raw() && raw.blocks(raw.ctx)==VOLUME+offset && end()==KUI_BOOT_FAULT_NONE);
        usable(true);
        return;
    case NO_CARD:
        /* An empty port: said as such, as often as it is asked. */
        assert(!open_raw() && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_NO_DEVICE);
        assert(!open_raw() && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_NO_DEVICE && s.opens==2);
        usable(true);
        return;
    case SAMPLE_SWAP:
        /* The card changes while it is being started: started again. */
        assert(!open_raw() && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_CARD_START && !kui_boot_storage_halted());
        assert(open_raw() && !raw.read(raw.ctx,offset,1,buf) && end()==KUI_BOOT_FAULT_NONE);
        usable(true);
        return;
    case NO_ID:
        /* A card answered and cannot be started: the caller starts it again. */
        assert(!open_raw() && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_CARD_START);
        assert(!open_raw() && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_CARD_START && s.opens==2);
        usable(true);
        return;
    case LIVE_READ:
        /* One read fails: the session reads nothing more, ends as a failed
         * read, and the same card is started again and read whole. */
        assert(open_raw() && !raw.read(raw.ctx,offset,1,buf) && raw.read(raw.ctx,offset+SCRATCH,1,buf));
        assert(raw.read(raw.ctx,offset,1,buf));         /* nothing more from this session */
        assert(end()==KUI_BOOT_FAULT_READ && !kui_boot_storage_halted());
        s.fault=OK;
        assert(open_raw() && !raw.read(raw.ctx,offset+SCRATCH,1,buf) && end()==KUI_BOOT_FAULT_NONE);
        usable(true);
        return;
    case LIVE_SWAP:
        /* The card changes while it is read: nothing read in that session
         * counts, even when every read came back whole. */
        assert(open_raw());
        (void)raw.read(raw.ctx,offset,1,buf);
        assert(end()==KUI_BOOT_FAULT_READ && !kui_boot_storage_halted());
        usable(true);
        return;
    case CAPACITY:
    case ADDRESS:
        /* Another card after the first answered: said at once, not read,
         * and taken only when the owner says Try again. */
        assert(open_raw() && end()==KUI_BOOT_FAULT_NONE);
        assert(!open_raw() && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_OTHER_CARD);
        assert(!open_raw() && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_OTHER_CARD && !kui_boot_storage_halted());
        assert(kui_boot_card_forget() && open_raw() && !kui_boot_card_forget());
        assert(end()==KUI_BOOT_FAULT_NONE && open_raw() && end()==KUI_BOOT_FAULT_NONE);
        s.busy=false;
        assert(!kui_boot_storage_halted());
        return;
    case RELEASE:
    case PENDING_RELEASE:
        /* The port does not come back to rest: nothing more on any card. */
        assert(open_raw() && !raw.read(raw.ctx,offset,1,buf) && end()==KUI_BOOT_FAULT_HALTED);
        usable(false);
        return;
    case PENDING_CLOSE:
        /* The drive is busy at the end and the port is still handed back. */
        assert(open_raw() && !raw.read(raw.ctx,offset,1,buf));
        enum kui_boot_fault ended=end();
        assert(ended==KUI_BOOT_FAULT_NONE || ended==KUI_BOOT_FAULT_READ);
        usable(true);
        return;
    case PENDING:
    case RESET:
        /* The drive itself is busy or asks for a reset: version 4's rule is
         * kept here, the port is not touched and the program stops. */
        assert(!open_raw() && !s.opens && kui_boot_sci_open_fault()==KUI_BOOT_FAULT_HALTED);
        usable(false);
        return;
    default:
        assert(0);
    }
}

int main(int argc,char **argv) {
    assert(argc==3 && (!strcmp(argv[1],"fat32") || !strcmp(argv[1],"exfat")));
    exfat=!strcmp(argv[1],"exfat");
    image=open(argv[2],O_RDONLY);
    assert(image>=0 && lseek(image,0,SEEK_END)==VOLUME*512u);
    const enum fault faults[]={OK,NO_CARD,NO_ID,SAMPLE_SWAP,LIVE_READ,LIVE_SWAP,CAPACITY,ADDRESS,
        RELEASE,PENDING_RELEASE,PENDING_CLOSE,PENDING,RESET};
    unsigned cases=0;
    for(unsigned layout=0;layout<2;layout++)
        for(size_t i=0;i<sizeof(faults)/sizeof(*faults);i++) {
            if(!run_case(argv[1],VERIFY_PASS,faults[i],layout,card_case)) return 1;
            ++cases;
        }
    assert(!close(image));
    printf("PASS boot disc 5 card port on %s, %u isolated cases: failed reads end a session, the port is used again, a lost port stops\n",
           argv[1],cases);
    return 0;
}
