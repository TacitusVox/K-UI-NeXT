/* SPDX-License-Identifier: GPL-3.0-only */
/* GUI-only compilation of the original SD adapter. The boot CD, freestanding
 * reader and diagnostic builds keep their existing source and bindings.
 * Instrument calls inside this adapter only. SCI2 uses the same CID parser
 * over a different bus and must not increment the legacy counters. */
#include "sci_audit.h"
#include "sci_sd_storage.h"
#include "../loader/sci_sd_bus.h"
#include "kui/vmu_backing.h"

#if !KUI_SCI2_STORAGE_GUI
#error "sd_gui.c requires the shared GUI storage configuration"
#endif

static struct kui_sci_audit legacy;

/* Count the actual dispatches, including failures and each split read,
 * after the adapter's transport selection and bounds checks. Use its
 * saturating increment. No logging, allocation or extra bus operations. */
#define kui_sci_sd_acquire()          (increment(&legacy.opens), (kui_sci_sd_acquire)())
#define kui_loader_sd_read(...)      (increment(&legacy.reads), (kui_loader_sd_read)(__VA_ARGS__))
#define kui_loader_sd_read_multi(...) (increment(&legacy.reads), (kui_loader_sd_read_multi)(__VA_ARGS__))
#define kui_sci_sd_write(...)        (increment(&legacy.writes), (kui_sci_sd_write)(__VA_ARGS__))
#define kui_sci_sd_sync(...)         (increment(&legacy.syncs), (kui_sci_sd_sync)(__VA_ARGS__))
#define kui_vmu_sd_identity_read(...) (increment(&legacy.identities), (kui_vmu_sd_identity_read)(__VA_ARGS__))
#include "sd.c"
#undef kui_sci_sd_acquire
#undef kui_loader_sd_read
#undef kui_loader_sd_read_multi
#undef kui_sci_sd_write
#undef kui_sci_sd_sync
#undef kui_vmu_sd_identity_read

void kui_sci_audit_copy(struct kui_sci_audit *out) {
    if(out) *out=legacy;
}

bool kui_sci_audit_idle(void) {
#ifdef KUI_SCI_ASYNC_RUNTIME
    if(sci_probe_poisoned) return false;
#endif
    return !connected && !kui_sci_sd_healthy() && !kui_sci_sd_faulted();
}

#if KUI_SCI2_NATIVE_GUI
/* The adapter owns the persistent transport selection and the boot marker.
 * Reuse them here without claiming a legacy connection or changing sd.c.
 * Only the filesystem worker may route a shared GUI session. */
static bool probing_sci;

enum kui_sci_route kui_sci_native_route(void) {
    probing_sci=false;
    if(!kui_sci_audit_idle() || kui_sci2_storage_blocked()) return KUI_SCI_ROUTE_REFUSED;
    unsigned target=requested==KUI_STORAGE_AUTO?selected:requested;
    if(target==KUI_STORAGE_SCI) return KUI_SCI_ROUTE_NATIVE;
    if(target==KUI_STORAGE_SCIF || target==KUI_STORAGE_IDE)
        return kui_sd_connect()?KUI_SCI_ROUTE_CONNECTED:KUI_SCI_ROUTE_REFUSED;

    /* No boot device hint. Keep the normal SCIF -> SCI -> IDE/CF order.
     * The middle step belongs to SCI2, so never use legacy AUTO here. */
    if(open_volume(NULL,KUI_STORAGE_SCIF)) {
        selected=KUI_STORAGE_SCIF;
        return KUI_SCI_ROUTE_CONNECTED;
    }
    probing_sci=true;
    return KUI_SCI_ROUTE_NATIVE;
}

void kui_sci_native_detected(void) {
    probing_sci=false;
    sci_detected=true;
    active=KUI_STORAGE_SCI;
}

void kui_sci_native_select(void) {
    if(requested==KUI_STORAGE_AUTO && selected==KUI_STORAGE_AUTO &&
       sci_detected && active==KUI_STORAGE_SCI) selected=KUI_STORAGE_SCI;
}

bool kui_sci_native_try_ide(void) {
    if(!probing_sci) return false;
    probing_sci=false;
    if(sci_detected || requested!=KUI_STORAGE_AUTO || selected!=KUI_STORAGE_AUTO ||
       !kui_sci_audit_idle() || kui_sci2_storage_blocked() || kui_cancelled()) return false;
    if(!open_volume(NULL,KUI_STORAGE_IDE)) return false;
    selected=KUI_STORAGE_IDE;
    return true;
}

void kui_sci_native_error(const struct kui_storage_errors *error) {
    if(!error || !error->total) return;
    /* Native sessions already enforce first failure. Do not associate
     * stale legacy command/response bytes with a new SCI2 error. */
    (void)failed(error->last_operation,error->last_result,KUI_STORAGE_SCI,
                 error->last_lba,error->last_count,false);
}
#endif
