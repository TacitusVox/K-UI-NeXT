/* SPDX-License-Identifier: GPL-3.0-only */
/* The loader's console part: the ports in turn, one reading session each,
 * and the hand-over. Called from the main thread only, with no worker
 * using storage. */
#include "load.h"
#include "exec.h"
#include "platform.h"
#include "boot_storage.h"
#include "kui/target.h"
#include <kos/thread.h>
#include <kos/timer.h>
#include <inttypes.h>

/* Waits with the buttons live. False: stopped. */
static bool wait_ms(unsigned ms, const struct kui_boot_hooks *hooks) {
    uint64_t until = timer_ms_gettime64() + ms;
    while(timer_ms_gettime64() < until) {
        if(hooks->cancelled()) return false;
        thd_sleep(10);
    }
    return !hooks->cancelled();
}

/* Starts the card on one port: once when nothing has answered there yet,
 * and up to five whole start sequences for a card that answered, now or
 * before. NONE: open for reading. */
static enum kui_boot_fault open_card(unsigned port, bool answered, struct kui_media_ops *raw,
    const struct kui_boot_hooks *hooks) {
    static const unsigned wait[KUI_BOOT5_CARD_STARTS] = {0, 50, 150, 300, 500};
    for(unsigned n = 0; n < KUI_BOOT5_CARD_STARTS; n++) {
        if(!wait_ms(wait[n], hooks)) return KUI_BOOT_FAULT_STOPPED;
        if(kui_boot_storage_halted()) return KUI_BOOT_FAULT_HALTED;
        uint64_t start = timer_us_gettime64();
        *raw = (struct kui_media_ops){0};
        if(kui_boot_read_open(port, raw)) {
            hooks->log("%s: started in %" PRIu64 " ms%s", kui_storage_name(port),
                (timer_us_gettime64() - start) / 1000u, n ? " after a repeat" : "");
            return KUI_BOOT_FAULT_NONE;
        }
        enum kui_boot_fault fault = kui_boot_read_open_fault();
        if(fault == KUI_BOOT_FAULT_HALTED || fault == KUI_BOOT_FAULT_OTHER_CARD) return fault;
        if(fault == KUI_BOOT_FAULT_NO_DEVICE && !answered) {
            hooks->log("%s: no card answered (%" PRIu64 " ms)", kui_storage_name(port),
                (timer_us_gettime64() - start) / 1000u);
            return fault;
        }
        answered = true;
        hooks->log("%s: the card does not start (%u of %u)", kui_storage_name(port), n + 1u,
            (unsigned)KUI_BOOT5_CARD_STARTS);
    }
    return KUI_BOOT_FAULT_CARD_START;
}

/* ---- the fault drill's planted faults (rehearsal page only) ---- */
static struct {
    enum kui_boot_plant kind;
    unsigned left;              /* sessions still to be spoiled */
    struct kui_media_ops real;
    uint32_t blocks;            /* read in this session */
    bool fired, failing;
} plant;
static unsigned restarts;
void kui_boot_plant(enum kui_boot_plant what) {
    plant.kind = what;
    plant.left = what == KUI_BOOT_PLANT_READ_TWICE ? 2u : what == KUI_BOOT_PLANT_NONE ? 0u : 1u;
}
unsigned kui_boot_restarts(void) { return restarts; }
static uint64_t planted_blocks(void *ctx) { (void)ctx; return plant.real.blocks(plant.real.ctx); }
static int planted_read(void *ctx, uint32_t block, size_t count, uint8_t *data) {
    (void)ctx;
    if(plant.failing) return -1;
    /* 300 KiB into a session: past the directories and tables, inside a
     * program file's body. */
    plant.blocks += (uint32_t)count;
    bool now = !plant.fired && plant.blocks >= 600u && plant.left;
    if(now) plant.fired = true;
    if(now && plant.kind != KUI_BOOT_PLANT_WRONG_BIT) {
        plant.left--;
        plant.failing = true;       /* as a card that stopped answering */
        return -1;
    }
    int result = plant.real.read(plant.real.ctx, block, count, data);
    if(now && !result) {
        plant.left--;
        data[count * 256u] ^= 0x04u;
    }
    return result;
}
static void planted(struct kui_media_ops *raw) {
    if(!plant.left) return;
    plant.real = *raw;
    plant.blocks = 0;
    plant.fired = plant.failing = false;
    *raw = (struct kui_media_ops){NULL, planted_blocks, planted_read, NULL, NULL};
}

/* One port. A failed read ends the session; the card is started again from
 * nothing and the whole file is read again, each file at most twice. No bad
 * block is passed on and nothing is patched. */
static enum kui_boot_fault load_port(unsigned port, const struct kui_boot_files *files,
    const struct kui_boot_hooks *hooks, struct kui_boot_loaded *out) {
    unsigned first = 0, tries[KUI_BOOT_FILES] = {0};
    const char *unread = NULL;      /* the first file that could not be read */
    bool answered = false;
    for(;;) {
        struct kui_media_ops raw;
        enum kui_boot_fault fault = open_card(port, answered, &raw, hooks);
        if(fault != KUI_BOOT_FAULT_NONE) {
            *out = (struct kui_boot_loaded){.path = unread ? unread : files->path[files->main]};
            return fault;
        }
        answered = true;
        planted(&raw);
        struct kui_boot_files rest = {.main = files->main > first ? files->main - first : 0u,
            .optional = files->optional > first ? files->optional - first : 0u};
        for(unsigned i = first; i < KUI_BOOT_FILES; i++) {
            rest.path[i - first] = files->path[i];
            rest.role[i - first] = files->role[i];
            rest.inside[i - first] = files->inside[i];
        }
        rest.header_only = files->header_only;
        uint64_t start = timer_us_gettime64();
        fault = kui_boot_load_files(&raw, port, &rest, out, hooks);
        uint64_t us = timer_us_gettime64() - start;
        enum kui_boot_fault end = kui_boot_read_close();
        if(end == KUI_BOOT_FAULT_HALTED) {
            kui_boot_loaded_free(out);
            return KUI_BOOT_FAULT_HALTED;
        }
        if(fault == KUI_BOOT_FAULT_NONE && end == KUI_BOOT_FAULT_NONE) {
            if(files->header_only) return fault;
            /* File system, checksum and record search included: not the bus's speed. */
            uint64_t rate10 = us ? (uint64_t)out->header.payload_bytes * UINT64_C(10000000) / (us * 1024u) : 0;
            hooks->log("%s: %" PRIu32 " bytes in %" PRIu64 " ms; %" PRIu64 ".%" PRIu64 " KiB/s with checks",
                out->path + 3, out->header.payload_bytes, us / 1000u, rate10 / 10u, rate10 % 10u);
            return fault;
        }
        if(fault == KUI_BOOT_FAULT_STOPPED || fault == KUI_BOOT_FAULT_MEMORY) return fault;
        if(fault != KUI_BOOT_FAULT_READ && end == KUI_BOOT_FAULT_NONE) {
            /* The card was read; it has no program that can be started. What
             * could not be read before is the more useful thing to say. */
            if(unread && fault >= KUI_BOOT_FAULT_FILE_MISSING) {
                out->path = unread;
                return KUI_BOOT_FAULT_READ;
            }
            return fault;
        }
        /* A failed read, or a session that did not end cleanly: never start
         * from it. */
        kui_boot_loaded_free(out);
        unsigned at = first;
        for(unsigned i = first; i < KUI_BOOT_FILES; i++) if(files->path[i] && files->path[i] == out->path) at = i;
        /* A file tried in passing is read twice like any other, and then
         * left without a word on the page. */
        bool passing = at < files->optional;
        if(!unread && !passing) unread = files->path[at];
        ++tries[at];
        if(hooks->file && !passing) hooks->file(port, files->path[at], KUI_BOOT_FAULT_READ);
        first = tries[at] < KUI_BOOT5_FILE_READS ? at : at + 1u;
        if(first >= KUI_BOOT_FILES || !files->path[first]) {
            out->path = unread ? unread : files->path[files->main];
            return KUI_BOOT_FAULT_READ;
        }
        hooks->log("%s: %s could not be read (try %u); the card is started again", kui_storage_name(port),
            files->path[at] + 3, tries[at]);
        restarts++;
    }
}

enum kui_boot_fault kui_boot_load(unsigned transport_filter, const struct kui_boot_files *files,
    const struct kui_boot_hooks *hooks, struct kui_boot_loaded *out, unsigned *transport) {
    *out = (struct kui_boot_loaded){0};
    *transport = KUI_STORAGE_AUTO;
    if(transport_filter > KUI_STORAGE_AUTO || !files || files->main >= KUI_BOOT_FILES ||
       !files->path[files->main]) return KUI_BOOT_FAULT_READ;
    enum kui_boot_fault verdict = KUI_BOOT_FAULT_NO_DEVICE;
    const char *path = files->path[files->main];
    restarts = 0;
    /* A card without a program on one port must not hide a program on
     * another: only a checked program chooses the port. A card that answered
     * and could not be read is not left for another port. When nothing
     * answers anywhere, the ports are asked once more. */
    for(unsigned round = 0; round < 2 && verdict == KUI_BOOT_FAULT_NO_DEVICE; round++) {
        if(round && !wait_ms(150, hooks)) break;
        for(unsigned attempt = 0;; attempt++) {
            unsigned port = kui_boot_port_at(transport_filter, attempt);
            if(port == KUI_STORAGE_AUTO || hooks->cancelled()) break;
            struct kui_boot_loaded image;
            enum kui_boot_fault fault = load_port(port, files, hooks, &image);
            if(fault == KUI_BOOT_FAULT_NO_DEVICE) continue;
            bool final = fault == KUI_BOOT_FAULT_NONE || fault == KUI_BOOT_FAULT_STOPPED ||
                fault == KUI_BOOT_FAULT_MEMORY || fault == KUI_BOOT_FAULT_HALTED ||
                fault == KUI_BOOT_FAULT_READ || fault == KUI_BOOT_FAULT_CARD_START ||
                fault == KUI_BOOT_FAULT_OTHER_CARD;
            /* What the first card that answered said is kept. */
            if(final || verdict == KUI_BOOT_FAULT_NO_DEVICE) {
                verdict = fault;
                path = image.path;
                *transport = port;
                if(fault == KUI_BOOT_FAULT_NONE) *out = image;
            }
            if(final) goto done;
        }
    }
done:
    kui_boot_plant(KUI_BOOT_PLANT_NONE);
    kui_media_set(NULL);
    kui_sd_set_params(KUI_STORAGE_AUTO, true);
    if(verdict != KUI_BOOT_FAULT_NONE) {
        *out = (struct kui_boot_loaded){.path = path};
        if(verdict != KUI_BOOT_FAULT_HALTED && hooks->cancelled()) verdict = KUI_BOOT_FAULT_STOPPED;
        if(kui_boot_storage_halted()) verdict = KUI_BOOT_FAULT_HALTED;
    }
    return verdict;
}

#ifdef KUI_SH_COMPILER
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
#endif

bool kui_boot_check_card(unsigned transport_filter, const struct kui_boot_hooks *hooks) {
    static const char *const paths[] = {"0:/KUI/boot.kui", "0:/KUI/runtime.kui", "0:/KUI/recovery.kui",
        "0:/KUI/tools.kui", "0:/KUI/bootdisc.kui"};
    for(unsigned attempt = 0;; attempt++) {
        unsigned port = kui_boot_port_at(transport_filter, attempt);
        if(port == KUI_STORAGE_AUTO || hooks->cancelled()) break;
        struct kui_media_ops raw;
        enum kui_boot_fault fault = open_card(port, false, &raw, hooks);
        if(fault == KUI_BOOT_FAULT_HALTED) return false;
        if(fault != KUI_BOOT_FAULT_NONE) {
            if(fault != KUI_BOOT_FAULT_NO_DEVICE)
                hooks->log("%s: %s", kui_storage_name(port), kui_boot_fault_name(fault));
            continue;
        }
        hooks->log("%s: card of %" PRIu64 " MiB", kui_storage_name(port), raw.blocks(raw.ctx) / 2048u);
        for(unsigned i = 0; i < sizeof(paths) / sizeof(paths[0]) && !hooks->cancelled(); i++) {
            /* Each file as the kind of program its name stands for. */
            const struct kui_boot_files one = {.path = {paths[i]}, .role = {i == 3 ? KUI_BOOT_ROLE_TOOLS :
                i == 4 ? KUI_BOOT_ROLE_DISC : KUI_BOOT_ROLE_KUI}};
            struct kui_boot_loaded image = {0};
            uint64_t start = timer_us_gettime64();
            fault = kui_boot_load_files(&raw, port, &one, &image, hooks);
            uint64_t us = timer_us_gettime64() - start;
            if(fault == KUI_BOOT_FAULT_NONE) {
                uint64_t rate = us ? (uint64_t)image.header.payload_bytes * UINT64_C(1000000) / (us * 1024u) : 0;
                hooks->log("%s: whole, build %s, %" PRIu32 " bytes, %" PRIu64 " ms (%" PRIu64 " KiB/s)", paths[i] + 3,
                    image.header.build, image.header.payload_bytes, us / 1000u, rate);
            }
            kui_boot_loaded_free(&image);
            /* What is wrong with the card is the same for every file; after a
             * failed read nothing more is asked of this session. */
            if((fault >= KUI_BOOT_FAULT_NO_DEVICE && fault <= KUI_BOOT_FAULT_NO_FILESYSTEM) ||
               fault == KUI_BOOT_FAULT_READ || fault == KUI_BOOT_FAULT_MEMORY) {
                hooks->log("%s: %s", kui_storage_name(port), kui_boot_fault_name(fault));
                break;
            }
        }
        fault = kui_boot_read_close();
        if(fault == KUI_BOOT_FAULT_HALTED) return false;
        if(fault == KUI_BOOT_FAULT_READ)
            hooks->log("%s: the card stopped answering; what was read before it is above", kui_storage_name(port));
    }
    kui_media_set(NULL);
    kui_sd_set_params(KUI_STORAGE_AUTO, true);
    return !kui_boot_storage_halted();
}
