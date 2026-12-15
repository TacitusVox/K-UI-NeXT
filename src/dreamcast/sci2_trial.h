/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_TRIAL_H
#define KUI_SCI2_TRIAL_H
#include <stdbool.h>
#include <stdint.h>

/* Call outside a mount, with the gate holding the original card identity.
 * Each pass opens and closes its own device. A failure refuses capture. */
bool kui_sci2_trial(uint64_t blocks,bool writable);
#endif
