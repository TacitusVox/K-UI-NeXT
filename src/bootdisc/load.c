/* SPDX-License-Identifier: GPL-3.0-only */
/* The loader of boot disc 5 for one open card. Free of the console:
 * tests/test_boot5_load.c runs it on a card image.
 *
 * A file is read whole, from its first byte, in pieces of 128 KiB into one
 * buffer: the header is judged after the first piece, the checksum and the
 * record search follow each piece, and nothing is read or walked twice. */
#include "load.h"
#include "kui/boot_volume.h"
#include "kui/ext4_boot.h"
#include "kui/storage_policy.h"
#include "ff.h"
#include <stdlib.h>
#include <string.h>

const char *kui_boot_fault_name(enum kui_boot_fault fault) {
    static const char *const names[KUI_BOOT_FAULT_COUNT] = {
        "OK", "stopped", "no device", "card did not start", "another card",
        "partition layout not supported", "more than one possible volume", "partition table invalid",
        "no FAT32, exFAT or ext4 file system", "file missing", "could not be read",
        "checksum wrong", "not a K-UI program", "too large", "no port record",
        "a boot program", "wrong kind of program", "not enough memory",
        "loaded at an unsafe address", "storage halted", "not on the disc",
    };
    return fault < KUI_BOOT_FAULT_COUNT ? names[fault] : "unknown";
}

void kui_boot_loaded_free(struct kui_boot_loaded *image) {
    if(!image) return;
    free(image->allocation);
    image->allocation = NULL;
    image->payload = NULL;
}

/* No other file name can help after these. A failed read ends the
 * session: the caller starts the card again and comes back. */
static bool settled(enum kui_boot_fault fault) {
    return fault == KUI_BOOT_FAULT_NONE || fault == KUI_BOOT_FAULT_STOPPED ||
        fault == KUI_BOOT_FAULT_MEMORY || fault == KUI_BOOT_FAULT_READ;
}

/* Version 4's rule: a program older than the port record is still started
 * from the serial adapter, except as the automatic override. */
static bool legacy(unsigned transport, const char *path) {
    return transport == KUI_STORAGE_SCIF && strcmp(path, "0:/KUI/boot.kui");
}

/* A pack that lies on the card as a file. */
static bool pack_file_read(void *ctx, unsigned copy, uint32_t sector, unsigned sectors, void *out) {
    FIL *file = ctx;
    UINT want = sectors * KUI_PACK_SECTOR, got = 0;
    return !copy && f_lseek(file, (FSIZE_t)sector * KUI_PACK_SECTOR) == FR_OK &&
        f_read(file, out, want, &got) == FR_OK && got == want;
}
static enum kui_boot_fault pack_place(FIL *file, const char *inside, struct kui_boot_loaded *out,
    FSIZE_t *size, const struct kui_boot_hooks *hooks) {
    struct kui_pack pack;
    const char *problem = *size > KUI_PACK_MAX_BYTES ? "larger than 64 MiB" :
        kui_pack_open(&pack, pack_file_read, NULL, file, 1, (uint32_t)*size);
    if(problem) {
        if(f_error(file)) return KUI_BOOT_FAULT_READ;
        hooks->log("The K-UI folder file: %s", problem);
        return KUI_BOOT_FAULT_NOT_KUI;
    }
    const struct kui_pack_entry *entry = kui_pack_find(&pack, inside);
    enum kui_boot_fault fault = KUI_BOOT_FAULT_FILE_MISSING;
    if(entry) {
        *size = entry->bytes;
        fault = f_lseek(file, entry->offset) == FR_OK ? KUI_BOOT_FAULT_NONE : KUI_BOOT_FAULT_READ;
    }
    out->pack = pack.info;
    kui_pack_close(&pack);
    return fault;
}

static enum kui_boot_fault read_file(const char *path, const char *inside, bool header_only,
    enum kui_boot_role role, unsigned transport, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks) {
    FIL file;
    FRESULT opened = f_open(&file, path, FA_READ);
    if(opened == FR_NO_FILE || opened == FR_NO_PATH) return KUI_BOOT_FAULT_FILE_MISSING;
    if(opened != FR_OK) return KUI_BOOT_FAULT_READ;
    enum kui_boot_fault fault = KUI_BOOT_FAULT_READ;
    uint8_t *buffer = NULL;
    FSIZE_t size = f_size(&file);
    if(inside && (fault = pack_place(&file, inside, out, &size, hooks)) != KUI_BOOT_FAULT_NONE) goto close;
    fault = KUI_BOOT_FAULT_READ;
    if(size < KUI_BOOT5_HEADER_BYTES + 4u) { fault = KUI_BOOT_FAULT_NOT_KUI; goto close; }
    if(size > KUI_BOOT5_HEADER_BYTES + KUI_BOOT5_MAX_PAYLOAD) { fault = KUI_BOOT_FAULT_TOO_BIG; goto close; }
    uint32_t bytes = (uint32_t)size;
    /* The payload begins 64 bytes in: at a multiple of 32, as the buffer. */
    buffer = aligned_alloc(32, (bytes + 31u) & ~(size_t)31u);
    if(!buffer) { fault = KUI_BOOT_FAULT_MEMORY; goto close; }
    struct kui_boot_scan scan;
    kui_boot_scan_begin(&scan);
    for(uint32_t done = 0; done < bytes;) {
        UINT want = bytes - done < KUI_BOOT5_PIECE ? bytes - done : KUI_BOOT5_PIECE, got = 0;
        if(f_read(&file, buffer + done, want, &got) != FR_OK || got != want) goto close;
        if(!done) {
            fault = kui_boot_header_check(buffer, bytes, &out->header);
            if(fault != KUI_BOOT_FAULT_NONE || header_only) goto close;
            fault = KUI_BOOT_FAULT_READ;
        }
        done += got;
        kui_boot_scan_add(&scan, buffer + KUI_BOOT5_HEADER_BYTES, done - KUI_BOOT5_HEADER_BYTES,
            out->header.payload_bytes);
        if(hooks->progress) hooks->progress(transport, path, done, bytes);
        if(hooks->cancelled()) { fault = KUI_BOOT_FAULT_STOPPED; goto close; }
    }
    fault = kui_boot_scan_end(&scan, &out->header, legacy(transport, path));
    if(fault == KUI_BOOT_FAULT_NONE) fault = kui_boot_scan_role(&scan, role);
    if(fault == KUI_BOOT_FAULT_NONE) {
        kui_boot_scan_patch(&scan, buffer + KUI_BOOT5_HEADER_BYTES, transport);
        out->role = role;
        out->origin = kui_boot_scan_origin(&scan, buffer + KUI_BOOT5_HEADER_BYTES);
    }
close:
    if(f_close(&file) != FR_OK && fault == KUI_BOOT_FAULT_NONE) fault = KUI_BOOT_FAULT_READ;
    if(fault == KUI_BOOT_FAULT_NONE && !header_only) {
        out->allocation = buffer;
        out->payload = buffer + KUI_BOOT5_HEADER_BYTES;
    } else free(buffer);
    return fault;
}

/* The same checks on a file that comes from the disc in whole sectors. */
static enum kui_boot_fault read_copy(struct kui_pack *pack, const struct kui_pack_entry *entry, unsigned copy,
    const char *path, enum kui_boot_role role, unsigned transport, uint8_t *buffer, struct kui_boot_loaded *out,
    const struct kui_boot_hooks *hooks) {
    struct kui_boot_scan scan;
    kui_boot_scan_begin(&scan);
    for(uint32_t done = 0; done < entry->bytes;) {
        for(uint32_t part = 0; part < KUI_BOOT5_PIECE && done < entry->bytes; part += KUI_PACK_RUN * KUI_PACK_SECTOR) {
            uint32_t left = (entry->bytes - done + KUI_PACK_SECTOR - 1u) / KUI_PACK_SECTOR;
            uint32_t run = left < KUI_PACK_RUN ? left : KUI_PACK_RUN;
            if(!pack->read(pack->ctx, copy, (entry->offset + done) / KUI_PACK_SECTOR, run, buffer + done))
                return KUI_BOOT_FAULT_READ;
            done = left == run ? entry->bytes : done + run * KUI_PACK_SECTOR;
        }
        if(!scan.summed) {
            enum kui_boot_fault fault = kui_boot_header_check(buffer, entry->bytes, &out->header);
            if(fault != KUI_BOOT_FAULT_NONE) return fault;
        }
        kui_boot_scan_add(&scan, buffer + KUI_BOOT5_HEADER_BYTES, done - KUI_BOOT5_HEADER_BYTES,
            out->header.payload_bytes);
        if(hooks->progress) hooks->progress(KUI_STORAGE_AUTO, path, done, entry->bytes);
        if(hooks->cancelled()) return KUI_BOOT_FAULT_STOPPED;
    }
    enum kui_boot_fault fault = kui_boot_scan_end(&scan, &out->header, false);
    if(fault == KUI_BOOT_FAULT_NONE) fault = kui_boot_scan_role(&scan, role);
    if(fault != KUI_BOOT_FAULT_NONE) return fault;
    out->payload = buffer + KUI_BOOT5_HEADER_BYTES;
    kui_boot_scan_patch(&scan, out->payload, transport);
    out->role = role;
    out->origin = kui_boot_scan_origin(&scan, out->payload);
    return KUI_BOOT_FAULT_NONE;
}
enum kui_boot_fault kui_boot_load_pack(struct kui_pack *pack, const char *name, enum kui_boot_role role,
    unsigned transport, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks) {
    const char *path = role == KUI_BOOT_ROLE_TOOLS ? "0:/KUI/tools.kui" : "0:/KUI/runtime.kui";
    *out = (struct kui_boot_loaded){.path = path, .pack = pack->info};
    const struct kui_pack_entry *entry = kui_pack_find(pack, name);
    if(!entry) return KUI_BOOT_FAULT_FILE_MISSING;
    if(entry->bytes < KUI_BOOT5_HEADER_BYTES + 4u) return KUI_BOOT_FAULT_NOT_KUI;
    if(entry->bytes > KUI_BOOT5_HEADER_BYTES + KUI_BOOT5_MAX_PAYLOAD) return KUI_BOOT_FAULT_TOO_BIG;
    uint8_t *buffer = aligned_alloc(32, (entry->bytes + KUI_PACK_SECTOR - 1u) & ~(size_t)(KUI_PACK_SECTOR - 1u));
    if(!buffer) return KUI_BOOT_FAULT_MEMORY;
    enum kui_boot_fault fault = KUI_BOOT_FAULT_READ;
    for(unsigned copy = 0; copy < pack->copies; copy++) {
        fault = read_copy(pack, entry, copy, path, role, transport, buffer, out, hooks);
        if(fault == KUI_BOOT_FAULT_NONE) { out->allocation = buffer; return fault; }
        if(fault == KUI_BOOT_FAULT_STOPPED) break;
        hooks->log("Disc, copy %u of %s: %s", copy + 1u, name, kui_boot_fault_name(fault));
    }
    kui_pack_free(pack, buffer);
    out->payload = NULL;
    out->origin = NULL;
    return fault;
}

/* A new view and a new mount for each file, as version 4: a failed read
 * leaves the file system layer closed for the session it happened in. */
static enum kui_boot_fault read_fat_file(const struct kui_media_ops *raw,
    const struct kui_volume *volume, unsigned transport, const struct kui_boot_files *files, unsigned at,
    struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks) {
    FATFS fs;
    enum kui_boot_fault fault = KUI_BOOT_FAULT_READ;
    if(!kui_media_boot_view(raw, volume)) goto finish;
    if(hooks->cancelled()) { fault = KUI_BOOT_FAULT_STOPPED; goto finish; }
    FRESULT mounted = f_mount(&fs, "0:", 1);
    if(mounted == FR_NO_FILESYSTEM ||
       (mounted == FR_OK && fs.fs_type != FS_FAT32 && fs.fs_type != FS_EXFAT)) {
        fault = KUI_BOOT_FAULT_NO_FILESYSTEM;
        goto finish;
    }
    if(mounted != FR_OK) {
        const char *problem = kui_media_problem();
        hooks->log("Mount failed: FatFs=%u%s%s", (unsigned)mounted, problem ? "; " : "", problem ? problem : "");
        goto finish;
    }
    fault = read_file(files->path[at], files->inside[at], files->header_only, (enum kui_boot_role)files->role[at],
        transport, out, hooks);
finish:
    /* Even a failed mount may have registered the stack-local FATFS. */
    if(f_mount(NULL, "0:", 0) != FR_OK && fault == KUI_BOOT_FAULT_NONE) fault = KUI_BOOT_FAULT_READ;
    kui_media_set(NULL);
    if(fault != KUI_BOOT_FAULT_NONE) kui_boot_loaded_free(out);
    return fault;
}

/* What to say when no file could be started: the first fault that is more
 * than a missing file, about that file; else that the main file is missing. */
struct verdict {
    enum kui_boot_fault fault;
    const char *path;
};
static void verdict_begin(struct verdict *verdict, const struct kui_boot_files *files) {
    verdict->fault = KUI_BOOT_FAULT_FILE_MISSING;
    verdict->path = files->path[files->main];
}
static void told(const struct kui_boot_hooks *hooks, unsigned transport, const char *path,
    enum kui_boot_fault fault) {
    hooks->log("%s: %s", path + 2, kui_boot_fault_name(fault));
    if(hooks->file) hooks->file(transport, path, fault);
}
static void verdict_add(struct verdict *verdict, enum kui_boot_fault fault, const char *path) {
    if(verdict->fault == KUI_BOOT_FAULT_FILE_MISSING && fault != KUI_BOOT_FAULT_FILE_MISSING) {
        verdict->fault = fault;
        verdict->path = path;
    }
}

/* A file tried in passing: missing costs nothing, anything else that is
 * wrong with the file itself one log line. A failed read is not passed by:
 * the card is started again first, as for every file. */
static bool passed_by(const struct kui_boot_files *files, unsigned attempt, enum kui_boot_fault fault,
    const struct kui_boot_hooks *hooks) {
    if(attempt >= files->optional || fault == KUI_BOOT_FAULT_NONE || fault == KUI_BOOT_FAULT_STOPPED ||
       fault == KUI_BOOT_FAULT_READ) return false;
    if(fault != KUI_BOOT_FAULT_FILE_MISSING && fault != KUI_BOOT_FAULT_NO_FILESYSTEM)
        hooks->log("%s: %s; not used", files->path[attempt] + 3, kui_boot_fault_name(fault));
    return true;
}

static enum kui_boot_fault read_fat(const struct kui_media_ops *raw, const struct kui_volume *volume,
    unsigned transport, const struct kui_boot_files *files, struct kui_boot_loaded *out,
    const struct kui_boot_hooks *hooks) {
    struct verdict verdict;
    verdict_begin(&verdict, files);
    for(unsigned attempt = 0;; ++attempt) {
        const char *path = attempt < KUI_BOOT_FILES ? files->path[attempt] : NULL;
        if(!path) break;
        out->path = path;
        if(hooks->cancelled()) return KUI_BOOT_FAULT_STOPPED;
        enum kui_boot_fault fault = read_fat_file(raw, volume, transport, files, attempt, out, hooks);
        if(passed_by(files, attempt, fault, hooks)) continue;
        if(settled(fault)) return fault;
        told(hooks, transport, path, fault);
        verdict_add(&verdict, fault, path);
        if(fault == KUI_BOOT_FAULT_NO_FILESYSTEM) break;
    }
    out->path = verdict.path;
    return verdict.fault;
}

/* ext4 keeps version 4's reader and its limits (4 MiB, one read of the
 * whole file by that reader, one walk for the port record). */
static enum kui_boot_fault read_ext4(const struct kui_media_ops *raw, unsigned transport,
    const struct kui_boot_files *files, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks,
    bool *no_ext4) {
    struct verdict verdict;
    verdict_begin(&verdict, files);
    *no_ext4 = false;
    for(unsigned attempt = 0;; ++attempt) {
        const char *path = attempt < KUI_BOOT_FILES ? files->path[attempt] : NULL;
        if(!path) break;
        out->path = path;
        if(hooks->cancelled()) return KUI_BOOT_FAULT_STOPPED;
        struct kui_runtime_image image = {0};
        enum kui_boot_fault fault;
        switch(kui_ext4_boot_read_path(raw, path + 2, &image, hooks->log, hooks->cancelled)) {
            case KUI_EXT4_BOOT_OK: {
                /* That reader has checked the file; the role is asked here. */
                struct kui_boot_scan scan;
                kui_boot_scan_begin(&scan);
                kui_boot_scan_add(&scan, image.data, image.info.payload_bytes, image.info.payload_bytes);
                fault = kui_boot_scan_role(&scan, (enum kui_boot_role)files->role[attempt]);
                if(fault != KUI_BOOT_FAULT_NONE) { kui_runtime_free(&image); break; }
                if(kui_storage_patch_boot(image.data, image.info.payload_bytes, transport) ||
                   legacy(transport, path)) {
                    out->role = (enum kui_boot_role)files->role[attempt];
                    out->origin = kui_boot_scan_origin(&scan, image.data);
                    out->allocation = image.data;
                    out->payload = image.data;
                    out->header.payload_bytes = image.info.payload_bytes;
                    out->header.memory_bytes = image.info.memory_bytes;
                    out->header.crc32 = image.info.crc32;
                    memcpy(out->header.build, image.info.build, sizeof(out->header.build));
                    return KUI_BOOT_FAULT_NONE;
                }
                kui_runtime_free(&image);
                fault = KUI_BOOT_FAULT_NO_RECORD;
                break;
            }
            case KUI_EXT4_BOOT_CANCELLED: return KUI_BOOT_FAULT_STOPPED;
            case KUI_EXT4_BOOT_MEMORY: return KUI_BOOT_FAULT_MEMORY;
            case KUI_EXT4_BOOT_NOT_FOUND: *no_ext4 = true; return KUI_BOOT_FAULT_NO_FILESYSTEM;
            case KUI_EXT4_BOOT_INVALID: out->path = verdict.path; return KUI_BOOT_FAULT_NO_FILESYSTEM;
            case KUI_EXT4_BOOT_IO: return KUI_BOOT_FAULT_READ;
            /* That reader does not say whether the file is absent or bad. */
            default: fault = KUI_BOOT_FAULT_FILE_MISSING; break;
        }
        if(passed_by(files, attempt, fault, hooks)) continue;
        told(hooks, transport, path, fault);
        verdict_add(&verdict, fault, path);
    }
    out->path = verdict.path;
    return verdict.fault;
}

bool kui_boot_files_for(enum kui_boot_mode mode, struct kui_boot_files *files) {
    *files = (struct kui_boot_files){0};
    for(unsigned i = 0; i < KUI_BOOT_FILES; i++) {
        files->path[i] = kui_boot_image_mode_path(mode, i);
        files->role[i] = mode == KUI_BOOT_MODE_TOOLS ? KUI_BOOT_ROLE_TOOLS : KUI_BOOT_ROLE_KUI;
    }
    files->main = mode == KUI_BOOT_MODE_AUTOBOOT ? 1u : 0u;
    return files->path[files->main] && !kui_boot_image_mode_path(mode, KUI_BOOT_FILES);
}

bool kui_boot_files_takeover(struct kui_boot_files *files, const char *path) {
    if(!files || !path || files->optional || files->path[KUI_BOOT_FILES - 1u]) return false;
    for(unsigned i = KUI_BOOT_FILES - 1u; i; i--) {
        files->path[i] = files->path[i - 1u];
        files->role[i] = files->role[i - 1u];
    }
    files->path[0] = path;
    files->role[0] = KUI_BOOT_ROLE_DISC;
    files->main++;
    files->optional = 1;
    return true;
}

enum kui_boot_fault kui_boot_load_volume(const struct kui_media_ops *raw, unsigned transport,
    enum kui_boot_mode mode, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks) {
    struct kui_boot_files files;
    if(!kui_boot_files_for(mode, &files)) { if(out) *out = (struct kui_boot_loaded){0}; return KUI_BOOT_FAULT_READ; }
    return kui_boot_load_files(raw, transport, &files, out, hooks);
}

enum kui_boot_fault kui_boot_load_files(const struct kui_media_ops *raw, unsigned transport,
    const struct kui_boot_files *files, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks) {
    if(!out) return KUI_BOOT_FAULT_READ;
    *out = (struct kui_boot_loaded){0};
    if(!raw || !raw->blocks || !raw->read || !hooks || !hooks->log || !hooks->cancelled ||
       transport >= KUI_STORAGE_AUTO || !files || files->main >= KUI_BOOT_FILES ||
       !files->path[0] || !files->path[files->main]) return KUI_BOOT_FAULT_READ;
    out->path = files->path[files->main];
    if(hooks->cancelled()) return KUI_BOOT_FAULT_STOPPED;
    struct kui_boot_layout layout;
    enum kui_boot_volume_result scan = kui_boot_volume_scan(raw, &layout);
    if(hooks->cancelled()) return KUI_BOOT_FAULT_STOPPED;
    switch(scan) {
        case KUI_BOOT_VOLUME_OK: break;
        case KUI_BOOT_VOLUME_IO: out->path = files->path[0]; return KUI_BOOT_FAULT_READ;
        case KUI_BOOT_VOLUME_UNSUPPORTED: return KUI_BOOT_FAULT_LAYOUT_UNSUPPORTED;
        case KUI_BOOT_VOLUME_AMBIGUOUS: return KUI_BOOT_FAULT_LAYOUT_AMBIGUOUS;
        default: return KUI_BOOT_FAULT_LAYOUT_INVALID;
    }
    const struct kui_boot_candidate *fat = NULL, *linux_volume = NULL, *whole = NULL;
    if(layout.count > 2) return KUI_BOOT_FAULT_LAYOUT_UNSUPPORTED;
    for(unsigned i = 0; i < layout.count; ++i) {
        const struct kui_boot_candidate *candidate = &layout.candidates[i];
        switch(candidate->kind) {
            case KUI_BOOT_VOLUME_FAT_CANDIDATE: fat = candidate; break;
            case KUI_BOOT_VOLUME_LINUX_CANDIDATE: linux_volume = candidate; break;
            case KUI_BOOT_VOLUME_RAW: whole = candidate; break;
            default: return KUI_BOOT_FAULT_LAYOUT_UNSUPPORTED;
        }
    }
    /* A boot partition decides: its missing or failed file is never made
     * good from the ext4 data volume beside it. */
    if(fat) return read_fat(raw, &fat->volume, transport, files, out, hooks);
    enum kui_boot_fault fat_fault = KUI_BOOT_FAULT_NO_FILESYSTEM;
    const char *fat_path = out->path;
    if(whole) {
        fat_fault = read_fat(raw, &whole->volume, transport, files, out, hooks);
        if(settled(fat_fault)) return fat_fault;
        fat_path = out->path;
    }
    if(whole || linux_volume) {
        bool no_ext4;
        enum kui_boot_fault fault = read_ext4(raw, transport, files, out, hooks, &no_ext4);
        /* Not ext4 at all: what the FAT attempt found is the answer. */
        if(no_ext4 && whole) { out->path = fat_path; return fat_fault; }
        return fault;
    }
    return KUI_BOOT_FAULT_LAYOUT_UNSUPPORTED;
}
