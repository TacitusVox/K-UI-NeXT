/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the production SD adapter with its existing bus doubles. */
#define main storage_error_baseline_main
#include "test_storage_errors.c"
#undef main
#include "../src/dreamcast/sci_audit.h"
#include "../src/dreamcast/sci2_gate.h"
#include "kui/vmu_backing.h"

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
int main(void) {
    uint8_t data[129u*512u]={0};
    struct kui_vmu_sd_identity id;
    kui_sci_audit_copy(NULL);
    healthy=false;
    assert(kui_sci_audit_idle());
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
    blocked=true;
    expect(2,3,2,1,2);
    puts("PASS legacy SCI audit: driver calls, split reads, connection reuse, CID, failures, SCIF/IDE exclusion");
    return 0;
}
