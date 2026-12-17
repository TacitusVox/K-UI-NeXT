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
