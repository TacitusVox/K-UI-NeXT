/* SPDX-License-Identifier: GPL-3.0-only */
/* The loader's console part: the ports in turn, one reading session each,
 * and the hand-over. Called from the main thread only, with no worker
 * using storage. */
#include "load.h"
#include "exec.h"
#include "platform.h"
#include "boot_storage.h"
#include <kos/timer.h>
#include <inttypes.h>

enum kui_boot_fault kui_boot_load(unsigned transport_filter, enum kui_boot_mode mode,
    const struct kui_boot_hooks *hooks, struct kui_boot_loaded *out, unsigned *transport) {
    enum kui_boot_fault fault = KUI_BOOT_FAULT_NO_DEVICE;
    *out = (struct kui_boot_loaded){0};
    *transport = KUI_STORAGE_AUTO;
    if(transport_filter > KUI_STORAGE_AUTO || !kui_boot_image_mode_path(mode, 0)) return KUI_BOOT_FAULT_READ;
    out->path = kui_boot_image_mode_path(mode, mode == KUI_BOOT_MODE_AUTOBOOT ? 1u : 0u);
    /* A card without a program on one port must not hide a program on
     * another. Only a checked program chooses the port. */
    for(unsigned attempt = 0;; attempt++) {
        unsigned candidate = kui_boot_transport_at(transport_filter, attempt);
        if(candidate == KUI_STORAGE_AUTO) break;
        if(hooks->cancelled()) { fault = KUI_BOOT_FAULT_STOPPED; break; }
        if(kui_boot_storage_halted()) { fault = KUI_BOOT_FAULT_HALTED; break; }
        struct kui_media_ops raw = {0};
        uint64_t init_start = timer_us_gettime64();
        bool connected = kui_boot_read_open(candidate, &raw);
        uint64_t init_us = timer_us_gettime64() - init_start;
        if(!connected) {
            kui_sd_disconnect();
            hooks->log("%s init: %" PRIu64 " ms; unavailable", kui_storage_name(candidate), init_us / 1000u);
            continue;
        }
        struct kui_boot_loaded image = {0};
        enum kui_boot_fault found = KUI_BOOT_FAULT_READ;
        uint64_t load_start = timer_us_gettime64();
        if(raw.read && raw.blocks && !raw.write && !raw.sync)
            found = kui_boot_load_volume(&raw, candidate, mode, &image, hooks);
        uint64_t load_us = timer_us_gettime64() - load_start;
        kui_sd_disconnect();
        if(kui_boot_storage_halted()) {
            /* Never start a program after a session that did not end cleanly. */
            kui_boot_loaded_free(&image);
            out->path = image.path;
            fault = KUI_BOOT_FAULT_HALTED;
            break;
        }
        hooks->log("%s: init %" PRIu64 " ms; load/check %" PRIu64 " ms",
            kui_storage_name(candidate), init_us / 1000u, load_us / 1000u);
        if(found == KUI_BOOT_FAULT_NONE) {
            /* File system, checksum and record search included: not the bus's speed. */
            uint64_t rate10 = load_us ? (uint64_t)image.header.payload_bytes * UINT64_C(10000000) / (load_us * 1024u) : 0;
            hooks->log("%s: %" PRIu32 " bytes; %" PRIu64 ".%" PRIu64 " KiB/s with checks",
                image.path + 2, image.header.payload_bytes, rate10 / 10u, rate10 % 10u);
            *out = image;
            *transport = candidate;
            fault = found;
            break;
        }
        hooks->log("%s: %s", kui_storage_name(candidate), kui_boot_fault_name(found));
        /* What a card that answered said is worth more than a silent port. */
        if(fault == KUI_BOOT_FAULT_NO_DEVICE || found == KUI_BOOT_FAULT_STOPPED ||
           found == KUI_BOOT_FAULT_MEMORY) {
            fault = found;
            out->path = image.path;
            *transport = candidate;
        }
        if(found == KUI_BOOT_FAULT_STOPPED || found == KUI_BOOT_FAULT_MEMORY) break;
    }
    kui_media_set(NULL);
    kui_sd_set_params(KUI_STORAGE_AUTO, true);
    if(fault != KUI_BOOT_FAULT_NONE && fault != KUI_BOOT_FAULT_HALTED && hooks->cancelled())
        fault = KUI_BOOT_FAULT_STOPPED;
    return fault;
}

enum kui_boot_fault kui_boot_hand_over(struct kui_boot_loaded *image, kui_log_fn log) {
    /* The copy runs forward from a word-aligned buffer above the place the
     * program goes to; both, and the place itself, must end 64 KiB below the
     * stack, on which the copying code stands. */
    uintptr_t stack;
    __asm__ __volatile__("mov r15,%0" : "=r"(stack));
    uintptr_t source = (uintptr_t)image->payload;
    uint32_t bytes = image->header.payload_bytes;
    if(kui_boot_storage_halted() || (source & 3u) || source < 0x8c010000u || source >= 0x8d000000u ||
       bytes > 0x8d000000u - source || stack < 0x8c010000u + bytes + 65536u ||
       source + bytes > stack - 65536u) {
        log("Not started: unsafe addresses (image %08" PRIxPTR ", stack %08" PRIxPTR ")", source, stack);
        kui_boot_loaded_free(image);
        return KUI_BOOT_FAULT_ADDRESS;
    }
    kui_boot_exec(image->payload, bytes);
}

/* The entry points the version 4 screens call, until the new screens are in. */
static kui_cancel_fn old_cancelled;
static bool cancelled(void) { return old_cancelled(); }
static enum kui_runtime_result old_result(enum kui_boot_fault fault) {
    switch(fault) {
        case KUI_BOOT_FAULT_NONE: return KUI_RUNTIME_OK;
        case KUI_BOOT_FAULT_STOPPED: return KUI_RUNTIME_CANCELLED;
        case KUI_BOOT_FAULT_MEMORY: return KUI_RUNTIME_MEMORY;
        case KUI_BOOT_FAULT_CHECKSUM: return KUI_RUNTIME_CHECKSUM;
        case KUI_BOOT_FAULT_TOO_BIG: return KUI_RUNTIME_SIZE;
        case KUI_BOOT_FAULT_NOT_KUI: return KUI_RUNTIME_HEADER;
        case KUI_BOOT_FAULT_NO_RECORD: return KUI_RUNTIME_VERSION_ERROR;
        case KUI_BOOT_FAULT_ADDRESS: return KUI_RUNTIME_ADDRESS_ERROR;
        default: return KUI_RUNTIME_IO;
    }
}
static enum kui_runtime_result old_load(unsigned transport_filter, enum kui_boot_mode mode,
    kui_cancel_fn cancel, bool execute) {
    if(!cancel) return KUI_RUNTIME_IO;
    old_cancelled = cancel;
    const struct kui_boot_hooks hooks = {kui_log, cancelled, NULL};
    struct kui_boot_loaded image;
    unsigned transport;
    enum kui_boot_fault fault = kui_boot_load(transport_filter, mode, &hooks, &image, &transport);
    if(fault != KUI_BOOT_FAULT_NONE) {
        kui_log("Not started: %s%s%s", image.path ? image.path + 2 : "", image.path ? ": " : "",
            kui_boot_fault_name(fault));
        return old_result(fault);
    }
    if(!execute) {
        kui_log("Measured %s build %s; nothing started", kui_storage_name(transport), image.header.build);
        kui_boot_loaded_free(&image);
        return KUI_RUNTIME_OK;
    }
    kui_log("Checked. Starting %s build %s", kui_storage_name(transport), image.header.build);
    if(cancel()) { kui_boot_loaded_free(&image); return KUI_RUNTIME_CANCELLED; }
    return old_result(kui_boot_hand_over(&image, kui_log));
}
enum kui_runtime_result kui_bootstrap_start(unsigned transport_filter,
    enum kui_boot_mode mode, kui_cancel_fn cancel) {
    return old_load(transport_filter, mode, cancel, true);
}
enum kui_runtime_result kui_bootstrap_measure(unsigned transport_filter, kui_cancel_fn cancel) {
    return old_load(transport_filter, KUI_BOOT_MODE_NORMAL, cancel, false);
}
