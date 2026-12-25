/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise storage_session.c and sci2_native.c using a card image beneath
 * the SCI2 hardware boundary. Neither legacy handoff symbol is provided. */
#include "sci2_native.h"
#include "sci2_check.h"
#include "sci_audit.h"
#include "storage_session.h"
#include "kui/vmu_backing.h"
#include "diskio.h"

static bool browsing, streaming, writer;
void kui_log(const char *format, ...) {(void)format;}
bool kui_cancelled(void) {return test.stop;}
void kui_sd_set_params(unsigned transport,bool crc) {
    assert(transport==KUI_STORAGE_AUTO && crc && !test.connected);
}
unsigned kui_storage_selected(void) {
    if(scenario_is("unselected"))return KUI_STORAGE_AUTO;
    if(scenario_is("other"))return KUI_STORAGE_IDE;
    if(scenario_is("scif") || !active_bba)return KUI_STORAGE_SCIF;
    return KUI_STORAGE_SCI;
}
bool kui_storage_sci_reserved(void) {
    return scenario_is("reserved") || kui_storage_selected()==KUI_STORAGE_SCI;
}
enum kui_sci_route kui_sci_native_route(void) {
    assert(!test.connected && !leased && !unsafe);
    if(kui_storage_selected()==KUI_STORAGE_SCI)return KUI_SCI_ROUTE_NATIVE;
    assert(kui_storage_selected()==KUI_STORAGE_SCIF || kui_storage_selected()==KUI_STORAGE_IDE);
    assert(kui_sd_connect());
    return KUI_SCI_ROUTE_CONNECTED;
}
bool kui_sci_audit_idle(void) {return !test.connected && !scenario_is("legacy");}
bool kui_sci2_storage_faulted(void) {return unsafe;}
bool kui_sci2_active(void) {return leased;}
void kui_sci2_halt(const char *reason) {
    unsafe=true;
    if(!*sci2_fault)sci2_fault=reason;
}
const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {return NULL;}
void kui_sci_native_select(void) {assert(leased && streaming && writer!=browsing);}
bool kui_sci_native_try_ide(void) {return false;}
static void protected_card(void) {
    struct kui_volume v={.count=(uint32_t)test.blocks};
    assert(!test.connected && !test.active && !leased && kui_media_boot_view(&media,&v));
    test.active=leased=true;
}
bool kui_sci2_card_identity(struct kui_vmu_sd_identity *out) {
    assert(leased);
    *out=(struct kui_vmu_sd_identity){.cid={0x11},.sectors=test.blocks};
    return true;
}
bool kui_sci2_discover(struct kui_vmu_sd_identity *out) {
    assert(active_bba && !tried && !paused && !unsafe && kui_storage_session_owned());
    tried=true;
    if(scenario_is("refused"))return false;
    protected_card();
    if(scenario_is("cancel"))test.stop=true;
    return kui_sci2_card_identity(out);
}
bool kui_sci2_native_stream(const struct kui_vmu_sd_identity *id,bool guarded) {
    assert(tried && !streaming && id->cid[0]==0x11 && guarded);
    protected_card();
    streaming=true;
    return true;
}
bool kui_sci2_native_enable_write(void) {
    assert(!browsing && streaming && leased && !writer && disk_status(0)==STA_PROTECT);
    writer=true;
    kui_media_set(&media);
    return true;
}
bool kui_sci2_close(void) {
    assert(leased && !closed && !test.connected && !test.files && !test.dirs);
    if(streaming) {
        assert(!active_bba && writer!=browsing);
        closed=true;
        if(scenario_is("unsafe"))kui_sci2_halt("DMA release");
    }
    kui_media_set(NULL);
    test.active=leased=false;
    return !unsafe;
}
/* FTP and exports must never take the media scan's timeout retry path. */
bool kui_sci2_retire_read(void) {assert(0);return false;}
