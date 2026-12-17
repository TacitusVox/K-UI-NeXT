/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the production SD adapter with its existing bus doubles. */
#define main storage_error_baseline_main
#include "test_storage_errors.c"
#undef main
#include "../src/dreamcast/sci_audit.h"
#include "../src/dreamcast/sci2_gate.h"
#include "kui/vmu_backing.h"
#if KUI_SCI2_NATIVE_GUI
#include <sys/wait.h>
#include <unistd.h>
#endif

static bool blocked,bus_fault;
bool kui_sci2_storage_blocked(void) {return blocked;}
bool kui_sci_sd_faulted(void) {return bus_fault;}
int kui_vmu_sd_identity_read(struct kui_loader_sd *card,struct kui_vmu_sd_identity *out) {
    assert(card->ready);
    *out=(struct kui_vmu_sd_identity){.sectors=card->blocks,.high_capacity=true};
    return KUI_VMU_BACKING_OK;
}
static void expect(unsigned opens,unsigned reads,unsigned writes,unsigned ids,unsigned syncs) {
    struct kui_sci_audit s;
    kui_sci_audit_copy(&s);
    assert(s.opens==opens && s.reads==reads && s.writes==writes);
    assert(s.identities==ids && s.syncs==syncs);
}
#if KUI_SCI2_NATIVE_GUI
static bool stopped;
bool kui_cancelled(void) {return stopped;}

/* Each case starts with a fresh adapter, without adding production controls
 * that reset the boot selection or release another session's device. */
enum route_case { PIN_SCIF, PIN_SCI, PIN_IDE, INVALID_SCI, BUSY, STOP, FAILURE, ROUTE_CASES };
static void route_case(enum route_case c) {
    kui_storage_boot_begin();
    assert(!kui_storage_boot_from_card() && kui_storage_selected()==KUI_STORAGE_AUTO);
    assert(!kui_sci_native_try_ide() && !kui_storage_sci_reserved());
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(c==PIN_SCIF) {
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_CONNECTED);
        assert(kui_storage_selected()==KUI_STORAGE_SCIF);
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_REFUSED && media.read);
        kui_sd_disconnect();
        /* A benchmark on the other bus cannot repin AUTO or release
         * the Wi-Fi pin reservation when the benchmark ends. */
        kui_sd_set_params(KUI_STORAGE_SCI,true);
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_NATIVE);
        kui_sci_native_detected();
        kui_sci_native_select();
        assert(kui_storage_active()==KUI_STORAGE_SCI && kui_sd_active_sci()==KUI_STORAGE_SCI);
        assert(kui_storage_sci_reserved() && kui_storage_selected()==KUI_STORAGE_SCIF);
        kui_sd_set_params(KUI_STORAGE_AUTO,true);
        scif_result=-1;
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_REFUSED && !kui_sci_native_try_ide());
        assert(kui_storage_selected()==KUI_STORAGE_SCIF);
    } else if(c==BUSY) {
        blocked=true;
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_REFUSED && !media.read);
        blocked=false;
        healthy=true;
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_REFUSED && !media.read);
        healthy=false;
        bus_fault=true;
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_REFUSED && !media.read);
    } else {
        scif_result=-1;
        assert(kui_sci_native_route()==KUI_SCI_ROUTE_NATIVE);
        assert(kui_storage_selected()==KUI_STORAGE_AUTO && !kui_storage_sci_reserved());
        assert(!media.read && !media.write);
        if(c==PIN_IDE) {
            assert(kui_sci_native_try_ide() && !kui_sci_native_try_ide());
            assert(kui_storage_active()==KUI_STORAGE_IDE && kui_storage_selected()==KUI_STORAGE_IDE);
            kui_sd_disconnect();
            scif_result=0;
            assert(kui_sci_native_route()==KUI_SCI_ROUTE_CONNECTED);
            assert(kui_storage_active()==KUI_STORAGE_IDE);
            kui_sd_disconnect();
        } else if(c==STOP || c==FAILURE) {
            stopped=c==STOP;
            blocked=c==FAILURE;
            assert(!kui_sci_native_try_ide() && !media.read);
            stopped=blocked=false;
            assert(!kui_sci_native_try_ide() && kui_storage_selected()==KUI_STORAGE_AUTO);
        } else {
            kui_sci_native_detected();
            assert(kui_storage_sci_reserved() && kui_storage_active()==KUI_STORAGE_SCI);
            assert(!kui_sci_native_try_ide() && kui_storage_selected()==KUI_STORAGE_AUTO);
            if(c==PIN_SCI) {
                kui_sci_native_select();
                assert(kui_storage_selected()==KUI_STORAGE_SCI);
                scif_result=0;
                for(unsigned target=KUI_STORAGE_SCIF;target<=KUI_STORAGE_IDE;target+=2) {
                    kui_sd_set_params(target,true);
                    assert(kui_sci_native_route()==KUI_SCI_ROUTE_CONNECTED);
                    assert(kui_storage_active()==target && kui_storage_selected()==KUI_STORAGE_SCI);
                    kui_sd_disconnect();
                    kui_sd_set_params(KUI_STORAGE_AUTO,true);
                    assert(kui_sci_native_route()==KUI_SCI_ROUTE_NATIVE && !kui_sci_native_try_ide());
                    kui_sci_native_detected();
                    assert(kui_storage_active()==KUI_STORAGE_SCI);
                }
            }
        }
    }
    assert(!kui_storage_boot_from_card());
    expect(0,0,0,0,0);
}
static void routes(void) {
    for(unsigned i=0;i<ROUTE_CASES;i++) {
        pid_t pid=fork();
        assert(pid>=0);
        if(!pid) {route_case(i);_exit(0);}
        int status;
        assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
    }
    puts("PASS SCI2 GUI routing: AUTO order, explicit overrides, pin retention, busy/Stop and zero legacy calls");
}
static void native_errors(void) {
    struct kui_storage_errors e={0};
    kui_sci_native_error(&e);
    kui_sci_native_error(NULL);
    assert(!snapshot().total);
    e.total=1;e.last_operation=KUI_STORAGE_ERROR_WRITE;e.last_result=KUI_STORAGE_ERROR_TIMEOUT;
    e.last_lba=456;e.last_count=7;
    kui_sci_native_error(&e);
    e.last_operation=KUI_STORAGE_ERROR_READ;e.last_result=KUI_STORAGE_ERROR_CRC;
    e.last_lba=789;e.last_count=3;
    kui_sci_native_error(&e);
    e=snapshot();
    assert(e.total==2 && e.write_errors==1 && e.read_errors==1 && e.timeout_errors==1 && e.crc_errors==1);
    assert(e.last_transport==KUI_STORAGE_SCI && e.last_lba==789 && e.last_count==3);
    assert(!e.sd_detail_valid && !e.sd_command && !e.sd_response);
    kui_storage_errors_reset();
}
#endif
int main(void) {
    uint8_t data[129u*512u]={0};
    struct kui_vmu_sd_identity id;
    kui_sci_audit_copy(NULL);
    healthy=false;
    assert(kui_sci_audit_idle());
#if KUI_SCI2_NATIVE_GUI
    routes();
#endif
    bus_fault=true;
    assert(!kui_sci_audit_idle());
    bus_fault=false;
    expect(0,0,0,0,0);
    kui_sd_set_params(KUI_STORAGE_SCIF,true);
    assert(kui_sd_connect());
    assert(!kui_sci_audit_idle());
    assert(!media.read(NULL,1,1,data) && !media.write(NULL,1,1,data) && !media.sync(NULL));
    assert(!kui_sd_card_identity(&id));
    kui_sd_disconnect();
    kui_sd_set_params(KUI_STORAGE_IDE,true);
    assert(kui_sd_connect());
    assert(!kui_sci_audit_idle());
    assert(media.read(NULL,1,1,data) && media.write(NULL,1,1,data) && !media.sync(NULL));
    kui_sd_disconnect();
    kui_sd_set_params(KUI_STORAGE_SCI,true);
    blocked=true;
    assert(!kui_sd_connect());
    expect(0,0,0,0,0);
    blocked=false;
    healthy=true;
    assert(!kui_sci_audit_idle());
    init_result=KUI_LOADER_SD_TIMEOUT;
    assert(!kui_sd_connect());
    expect(1,0,0,0,0);
    init_result=KUI_LOADER_SD_OK;
    assert(kui_sd_connect() && kui_sd_connect());
    assert(media.read(NULL,0,0,data) && media.read(NULL,9999,2,data));
    assert(media.write(NULL,0,0,data) && media.write(NULL,0,1,NULL));
    disc_busy=true;
    assert(!kui_sd_card_identity(&id));
    expect(2,0,0,0,0);
    disc_busy=false;
    assert(kui_sd_card_identity(&id) && id.sectors==10000u);
    assert(!media.read(NULL,0,129,data));
    assert(single_read_calls==1 && multi_read_calls==1);
    assert(!media.write(NULL,0,2,data) && !media.sync(NULL));
    expect(2,2,1,1,1);
    read_result=KUI_LOADER_SD_CRC;
    write_result=KUI_LOADER_SD_TIMEOUT;
    sync_result=KUI_LOADER_SD_COMMAND;
    assert(media.read(NULL,1,1,data) && media.write(NULL,1,1,data) && media.sync(NULL));
    kui_sd_disconnect();
    healthy=false;
    assert(kui_sci_audit_idle());
    kui_storage_errors_reset();
#if KUI_SCI2_NATIVE_GUI
    native_errors();
#endif
    blocked=true;
    expect(2,3,2,1,2);
    puts("PASS legacy SCI audit: driver calls, split reads, connection reuse, CID, failures, SCIF/IDE exclusion");
    return 0;
}
