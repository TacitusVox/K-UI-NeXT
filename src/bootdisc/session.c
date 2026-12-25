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
    struct kui_boot_files files;
    if(transport_filter > KUI_STORAGE_AUTO || !kui_boot_files_for(mode, &files)) return KUI_BOOT_FAULT_READ;
    out->path = files.path[files.main];
    /* A card without a program on one port must not hide a program on
     * another. Only a checked program chooses the port. */
    for(unsigned attempt = 0;; attempt++) {
        unsigned candidate = kui_boot_port_at(transport_filter, attempt);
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

bool kui_boot_check_card(unsigned transport_filter, const struct kui_boot_hooks *hooks) {
    static const char *const paths[] = {"0:/KUI/boot.kui", "0:/KUI/runtime.kui", "0:/KUI/recovery.kui",
        "0:/KUI/tools.kui", "0:/KUI/bootdisc.kui"};
    for(unsigned attempt = 0;; attempt++) {
        unsigned port = kui_boot_port_at(transport_filter, attempt);
        if(port == KUI_STORAGE_AUTO || hooks->cancelled()) break;
        if(kui_boot_storage_halted()) return false;
        struct kui_media_ops raw = {0};
        uint64_t start = timer_us_gettime64();
        bool connected = kui_boot_read_open(port, &raw);
        uint64_t init_us = timer_us_gettime64() - start;
        if(!connected || !raw.read || !raw.blocks || raw.write || raw.sync) {
            kui_sd_disconnect();
            hooks->log("%s: no card answered (%" PRIu64 " ms)", kui_storage_name(port), init_us / 1000u);
            continue;
        }
        uint64_t blocks = raw.blocks(raw.ctx);
        hooks->log("%s: card of %" PRIu64 " MiB, started in %" PRIu64 " ms", kui_storage_name(port),
            blocks / 2048u, init_us / 1000u);
        for(unsigned i = 0; i < sizeof(paths) / sizeof(paths[0]) && !hooks->cancelled(); i++) {
            const struct kui_boot_files one = {{paths[i]}, 0};
            struct kui_boot_loaded image = {0};
            start = timer_us_gettime64();
            enum kui_boot_fault fault = kui_boot_load_files(&raw, port, &one, &image, hooks);
            uint64_t us = timer_us_gettime64() - start;
            if(fault == KUI_BOOT_FAULT_NONE) {
                uint64_t rate = us ? (uint64_t)image.header.payload_bytes * UINT64_C(1000000) / (us * 1024u) : 0;
                hooks->log("%s: whole, build %s, %" PRIu32 " bytes, %" PRIu64 " ms (%" PRIu64 " KiB/s)", paths[i] + 3,
                    image.header.build, image.header.payload_bytes, us / 1000u, rate);
            }
            kui_boot_loaded_free(&image);
            /* What is wrong with the card is the same for every file; after a
             * failed read nothing more is asked of it. */
            if((fault >= KUI_BOOT_FAULT_NO_DEVICE && fault <= KUI_BOOT_FAULT_NO_FILESYSTEM) ||
               fault == KUI_BOOT_FAULT_READ || fault == KUI_BOOT_FAULT_MEMORY) {
                hooks->log("%s: %s", kui_storage_name(port), kui_boot_fault_name(fault));
                break;
            }
        }
        kui_sd_disconnect();
        if(kui_boot_storage_halted()) return false;
    }
    kui_media_set(NULL);
    kui_sd_set_params(KUI_STORAGE_AUTO, true);
    return true;
}
