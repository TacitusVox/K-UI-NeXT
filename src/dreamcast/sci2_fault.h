/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_FAULT_H
#define KUI_SCI2_FAULT_H

#include <stdbool.h>
#include <stdint.h>

/* First failed physical request. Keep it separate from the failure
 * string since a clean timeout has its own strict read retry policy. */
enum { KUI_SCI2_REQUEST_CAP = 42 };
void kui_sci2_note_request(bool write,uint32_t lba,uint32_t count);
const char *kui_sci2_failed_request(void);

#endif
