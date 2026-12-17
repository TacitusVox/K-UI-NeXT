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

#endif
