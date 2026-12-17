/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_NATIVE_H
#define KUI_SCI2_NATIVE_H
#include "sci2_session.h"

/* Internal to the shared storage worker. Streaming reopens read-only.
 * Only the comparison below can promote its verified view to a writer. */
bool kui_sci2_native_stream(const struct kui_vmu_sd_identity *id,bool media);
bool kui_sci2_native_enable_write(void);
const char *kui_sci2_native_open(bool writable,enum kui_sci2_volume_mode mode);
const char *kui_sci2_native_finish_test(void);
const char *kui_sci2_native_close(void);
#endif
