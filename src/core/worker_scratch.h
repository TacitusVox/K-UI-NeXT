/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WORKER_SCRATCH_H
#define KUI_WORKER_SCRATCH_H

#include "kui/capture.h"
#include "kui/options.h"
#include "kui/media_container.h"

#define AVC_CACHE (32u * 1024u)
#define AVC_MAX (4u * 1024u * 1024u)
struct transfer;
struct avc_job {
    struct transfer *transfer;
    FIL source;
    FIL *dest;
    struct kui_sha256 hash;
    uint32_t size, filled, cached, written, crc, percent;
    uint32_t blocks[AVC_MAX / AVC_CACHE];
    uint8_t header[KUI_PREVIEW_HEADER_BYTES];
    bool io_error;
    uint32_t denied;
    uint8_t cache[AVC_CACHE];
};

/* Only the GUI's single I/O worker runs benchmarks, storage tests and
 * internet scans. Keep all three diagnostic buffers disjoint, even on
 * failure. The scan may reuse them only after optical DMA has drained.
 * No thread retains a module entry point or codec pointer between jobs. */
union kui_worker_scratch {
    struct {
        _Alignas(32) uint8_t data[KUI_OPT_CHUNK_MAX * KUI_RAW_BYTES];
        _Alignas(32) uint8_t pipe[2][KUI_CAPTURE_CHUNK * KUI_RAW_BYTES];
        _Alignas(32) uint32_t storage[256u * 1024u / sizeof(uint32_t)];
    } diagnostics;
    struct {
        _Alignas(64) uint8_t image[1536u * 1024u];
        struct avc_job job;
    } avc;
};
extern union kui_worker_scratch kui_worker_scratch;
_Static_assert(sizeof(kui_worker_scratch)==sizeof(kui_worker_scratch.diagnostics),
               "Preview scratch must fit the existing diagnostic buffers");
#endif
