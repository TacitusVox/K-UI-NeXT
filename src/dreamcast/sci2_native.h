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
#if KUI_SCI2_SPECIAL_GUI
uint32_t kui_sci2_native_crc(void);
const char *kui_sci2_native_reopen(bool writable,enum kui_sci2_volume_mode mode);
const char *kui_sci2_native_retry_read(uint64_t before);
bool kui_sci2_native_first_write_pending(void);
/* Only for the final protected, full-width saved-file Verify session. */
bool kui_sci2_native_verify_reads(bool enable);
bool kui_sci2_native_verify_recovered(void);
bool kui_sci2_retire_read(void);
#endif
#endif
