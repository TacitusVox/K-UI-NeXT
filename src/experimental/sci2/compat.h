/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 *
 * The original SCI microSD calls, served by SCI2. Each function keeps the
 * signature, result codes and card fields of the call named beside it, so
 * a caller's SCI branch can switch by name alone:
 *
 *   kui_sci_sd_acquire          kui_sci2_sd_acquire
 *   kui_sci_sd_release          kui_sci2_sd_release
 *   kui_sci_sd_healthy          kui_sci2_sd_healthy
 *   kui_sci_sd_faulted          kui_sci2_sd_faulted
 *   kui_sci_sd_release_problem  kui_sci2_sd_release_problem
 *   kui_loader_sd_init_bus      kui_sci2_sd_init
 *   kui_loader_sd_read          kui_sci2_sd_read
 *   kui_loader_sd_read_multi    kui_sci2_sd_read_multi
 *   kui_loader_sd_stream_start  kui_sci2_sd_stream_start
 *   kui_loader_sd_stream_next   kui_sci2_sd_stream_next
 *   kui_loader_sd_stream_stop   kui_sci2_sd_stream_stop
 *   kui_loader_sd_shutdown      kui_sci2_sd_shutdown
 *   kui_sci_sd_write            kui_sci2_sd_write
 *   kui_sci_sd_sync             kui_sci2_sd_sync
 *
 * One card and one owner, as before. The caller serializes every call.
 * Nothing here links the original bus or SD reader.
 *
 * Deliberate differences from the original:
 * - struct kui_loader_sd carries no bus callbacks. Its bus stays zeroed.
 * - stream_start returns after the first data token, not after R1.
 * - A poisoned SCI2 port or card stays quarantined until hardware reset.
 *   acquire then returns KUI_LOADER_SD_TIMEOUT and faulted stays true.
 *   Other failures clear ready and allow init after the next acquire.
 * - last_response holds 0xff except after a successful command, because
 *   SCI2 does not publish the rejected response byte.
 */
#ifndef KUI_SCI2_COMPAT_H
#define KUI_SCI2_COMPAT_H

#include "../../loader/sd_reader.h"
#include "sci2.h"
#include <stddef.h>

/* Where the port comes from. open fills *out and leaves the bus at card
 * setup speed. close returns false when the port could not be restored.
 * The console default wraps sci2_sh4_open and sci2_sh4_close. A host
 * build has no default and must install one before the first acquire. */
struct kui_sci2_sd_port {
    void *ctx;
    bool (*open)(void *ctx, struct sci2_io *out);
    bool (*close)(void *ctx);
    const char *(*fault)(void *ctx); /* Optional, NULL when healthy. */
};
/* Only while released. NULL restores the default. */
bool kui_sci2_sd_set_port(const struct kui_sci2_sd_port *port);

/* Optional DMA capture slots for multi-block reads, as sci2_prepare takes
 * them. Only while released. Without them, or on a port with no capture
 * callbacks, every read uses programmed transfers. NULL removes them. */
bool kui_sci2_sd_set_slots(uint8_t *slots, size_t bytes, uint32_t blocks);

enum kui_loader_sd_result kui_sci2_sd_acquire(void);
void kui_sci2_sd_release(void);
bool kui_sci2_sd_healthy(void);
bool kui_sci2_sd_faulted(void);
/* First fault of the current or last lease, NULL if none. */
const char *kui_sci2_sd_release_problem(void);
/* The port or card is reserved until hardware reset. */
bool kui_sci2_sd_quarantined(void);
/* Last SCI2 result behind a call below, for diagnostics only. */
enum sci2_result kui_sci2_sd_last(void);

enum kui_loader_sd_result kui_sci2_sd_init(struct kui_loader_sd *card);
enum kui_loader_sd_result kui_sci2_sd_read(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out);
enum kui_loader_sd_result kui_sci2_sd_read_multi(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out);
enum kui_loader_sd_result kui_sci2_sd_stream_start(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream,
    uint32_t lba, uint32_t count);
enum kui_loader_sd_result kui_sci2_sd_stream_next(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream, void *out);
enum kui_loader_sd_result kui_sci2_sd_stream_stop(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream);
void kui_sci2_sd_shutdown(struct kui_loader_sd *card);
enum kui_loader_sd_result kui_sci2_sd_write(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, const uint8_t *data);
enum kui_loader_sd_result kui_sci2_sd_sync(struct kui_loader_sd *card);

#endif
