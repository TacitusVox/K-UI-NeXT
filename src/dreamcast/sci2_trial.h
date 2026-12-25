/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_TRIAL_H
#define KUI_SCI2_TRIAL_H
#include <stdbool.h>
#include <stdint.h>

#if KUI_SCI2_SPECIAL_GUI
struct kui_storage_session;
/* Caller owns an unmounted protected SCI2 selection. On success it holds
 * the same card and extent, reopened in the requested mode. Always close
 * the session after use or refusal, including on Stop. */
bool kui_sci2_native_trial(struct kui_storage_session *card,bool writable);
#else
/* Call outside a mount, with the gate holding the original card identity.
 * Each pass opens and closes its own device. A failure refuses capture. */
bool kui_sci2_trial(uint64_t blocks,bool writable);
#endif
#endif
