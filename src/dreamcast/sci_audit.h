/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI_AUDIT_H
#define KUI_SCI_AUDIT_H

#include <stdbool.h>
#include <stdint.h>

/* Boot totals at the GUI's original SCI SD adapter, saturated at UINT32_MAX.
 * Count driver calls including failed calls, not sectors or session requests.
 * A reused connection does not add an open. Reads include the ordinary
 * comparison reads in Diagnostics, not the separate experimental engine.
 * CID and sync are distinct from reads and writes. */
struct kui_sci_audit {
    uint32_t opens,reads,writes,identities,syncs;
};

/* Copy on the sole storage worker, before publishing to the UI. This touches
 * only RAM and remains safe when further access to the card is prohibited. */
void kui_sci_audit_copy(struct kui_sci_audit *out);

/* Local adapter ownership only. Check the SCI2 gate, shared session and
 * optical drive separately before starting independent discovery. */
bool kui_sci_audit_idle(void);

#if KUI_SCI2_NATIVE_GUI
/* Shared GUI only. A connected result owns an ordinary SCIF or IDE card.
 * Native means SCI2 must probe SCI, never the old SD adapter. */
enum kui_sci_route {
    KUI_SCI_ROUTE_REFUSED, KUI_SCI_ROUTE_NATIVE, KUI_SCI_ROUTE_CONNECTED
};
enum kui_sci_route kui_sci_native_route(void);
/* Reserve SCI pins as soon as an SD card responds. Only a checked volume
 * may latch an AUTO selection. Explicit benchmark rows never change it. */
void kui_sci_native_detected(void);
void kui_sci_native_select(void);
/* Unpinned AUTO only, after a clean no-card result on SCI. */
bool kui_sci_native_try_ide(void);
/* Mirror each native session's first I/O failure into worker totals. */
struct kui_storage_errors;
void kui_sci_native_error(const struct kui_storage_errors *error);
#endif

#endif
