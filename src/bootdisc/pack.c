/* SPDX-License-Identifier: GPL-3.0-only */
#include "pack.h"
#include "kui/core.h"
#include <stdlib.h>
#include <string.h>

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint32_t sectors_of(uint32_t bytes) { return (bytes + KUI_PACK_SECTOR - 1u) / KUI_PACK_SECTOR; }

/* What the disc may name: small letters, digits, dots and dashes in up to
 * five parts. Never a way out of the folder, never the two names that only
 * a hand puts on a card, never the installer's own folders. */
static bool path_ok(const char *path) {
    static const char *const never[] = {"recovery.kui", "bootdisc.kui", "bootdisc-test.kui", "disc-pack.bin"};
    if(memchr(path, 0, KUI_PACK_PATH) == NULL || !path[0]) return false;
    for(unsigned i = 0; i < sizeof(never) / sizeof(never[0]); i++) if(!strcmp(path, never[i])) return false;
    if(!strncmp(path, "from-disc", 9) || !strncmp(path, "replaced-", 9)) return false;
    unsigned parts = 1;
    for(const char *p = path; *p; p++) {
        char c = *p;
        bool first = p == path || p[-1] == '/';
        if((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) continue;
        if(first || (c != '.' && c != '-' && c != '_' && c != '/')) return false;
        if((c == '/' || c == '.') && (p[1] == '/' || p[1] == '.' || !p[1])) return false;
        parts += c == '/';
    }
    return parts <= 5u;
}

void kui_pack_free(const struct kui_pack *pack, void *buffer) {
    if(!pack->stuck || !pack->stuck()) free(buffer);
}

static const char *open_copy(struct kui_pack *pack, unsigned copy, uint32_t room) {
    uint8_t *head = aligned_alloc(32u, KUI_PACK_SECTOR);
    if(!head) return "not enough memory";
    const char *problem = NULL;
    uint8_t *table = NULL;
    uint32_t head_bytes = 0, files = 0, bytes = 0;
    if(!pack->read(pack->ctx, copy, 0, 1, head)) { problem = "its first page was not read"; goto done; }
    if(memcmp(head, "KUIPACK1", 8)) { problem = "no K-UI folder"; goto done; }
    if(le32(head + 8) != 1u) { problem = "a folder of a later kind"; goto done; }
    head_bytes = le32(head + 12); bytes = le32(head + 16); files = le32(head + 20);
    if(kui_crc32(0, head, KUI_PACK_HEAD - 4u) != le32(head + KUI_PACK_HEAD - 4u) ||
       !files || files > KUI_PACK_MAX_FILES || head_bytes != KUI_PACK_HEAD + files * sizeof(struct kui_pack_entry) ||
       bytes > KUI_PACK_MAX_BYTES || bytes % KUI_PACK_SECTOR || bytes <= head_bytes || (room && bytes > room)) {
        problem = "its list is damaged";
        goto done;
    }
    uint32_t whole = sectors_of(head_bytes);
    table = aligned_alloc(32u, whole * KUI_PACK_SECTOR);
    if(!table) { problem = "not enough memory"; goto done; }
    memcpy(table, head, KUI_PACK_SECTOR);
    for(uint32_t at = 1; at < whole;) {
        uint32_t run = whole - at < KUI_PACK_RUN ? whole - at : KUI_PACK_RUN;
        if(!pack->read(pack->ctx, copy, at, run, table + at * KUI_PACK_SECTOR)) { problem = "its list was not read"; goto done; }
        at += run;
    }
    if(kui_crc32(0, table + KUI_PACK_HEAD, head_bytes - KUI_PACK_HEAD) != le32(head + 24)) {
        problem = "its list is damaged";
        goto done;
    }
    pack->entries = malloc(files * sizeof(*pack->entries));
    if(!pack->entries) { problem = "not enough memory"; goto done; }
    memcpy(pack->entries, table + KUI_PACK_HEAD, files * sizeof(*pack->entries));
    for(uint32_t i = 0; i < files; i++) {
        const struct kui_pack_entry *e = &pack->entries[i];
        if(!path_ok(e->path) || !e->bytes || e->offset % KUI_PACK_SECTOR || e->offset < whole * KUI_PACK_SECTOR ||
           e->offset >= bytes || e->bytes > bytes - e->offset) { problem = "its list names something wrong"; break; }
    }
    if(!problem) {
        pack->info.bytes = bytes;
        pack->info.files = files;
        memcpy(pack->info.build, head + 28, 12);
        pack->info.build[12] = 0;
        memcpy(pack->info.made, head + 40, 23);
        pack->info.made[23] = 0;
    } else { free(pack->entries); pack->entries = NULL; }
done:
    kui_pack_free(pack, table);
    kui_pack_free(pack, head);
    return problem;
}

const char *kui_pack_open(struct kui_pack *pack, kui_pack_read_fn read, kui_pack_stuck_fn stuck, void *ctx,
    unsigned copies, uint32_t room) {
    *pack = (struct kui_pack){.read = read, .stuck = stuck, .ctx = ctx, .copies = copies};
    const char *problem = NULL;
    for(unsigned copy = 0; copy < copies; copy++) {
        const char *why = open_copy(pack, copy, room);
        if(!why) return NULL;
        if(!problem) problem = why;
    }
    return problem ? problem : "no K-UI folder";
}
void kui_pack_close(struct kui_pack *pack) {
    free(pack->entries);
    kui_pack_free(pack, pack->window);
    *pack = (struct kui_pack){0};
}
const struct kui_pack_entry *kui_pack_find(const struct kui_pack *pack, const char *path) {
    for(uint32_t i = 0; i < pack->info.files; i++) if(!strcmp(pack->entries[i].path, path)) return &pack->entries[i];
    return NULL;
}
bool kui_pack_window(struct kui_pack *pack, uint32_t bytes) {
    uint32_t sectors = bytes / KUI_PACK_SECTOR;
    if(pack->window || sectors < KUI_PACK_RUN) return pack->window != NULL;
    pack->window = aligned_alloc(32u, sectors * KUI_PACK_SECTOR);
    pack->window_sectors = pack->window ? sectors : 0;
    pack->window_have = 0;
    return pack->window != NULL;
}

/* Sectors of the first copy, through the window. A run that fails leaves
 * the window with what came before it. */
static const uint8_t *windowed(struct kui_pack *pack, uint32_t sector) {
    if(sector < pack->window_at || sector >= pack->window_at + pack->window_have) {
        uint32_t end = sectors_of(pack->info.bytes);
        pack->window_at = sector;
        pack->window_have = 0;
        while(pack->window_have < pack->window_sectors && sector + pack->window_have < end) {
            uint32_t at = sector + pack->window_have, run = end - at;
            if(run > pack->window_sectors - pack->window_have) run = pack->window_sectors - pack->window_have;
            if(run > KUI_PACK_RUN) run = KUI_PACK_RUN;
            if(!pack->read(pack->ctx, 0, at, run, pack->window + pack->window_have * KUI_PACK_SECTOR)) break;
            pack->window_have += run;
        }
        if(!pack->window_have) return NULL;
    }
    return pack->window + (sector - pack->window_at) * KUI_PACK_SECTOR;
}

enum kui_pack_result kui_pack_file(struct kui_pack *pack, const struct kui_pack_entry *entry, unsigned copy,
    kui_pack_take_fn take, void *ctx, uint8_t *piece, uint32_t piece_bytes) {
    uint32_t sector = entry->offset / KUI_PACK_SECTOR, crc = 0, most = piece_bytes / KUI_PACK_SECTOR;
    if(!most) return KUI_PACK_READ;
    for(uint32_t done = 0; done < entry->bytes;) {
        uint32_t left = sectors_of(entry->bytes - done), have;
        /* A long run that fails at a bad place says nothing about this
         * file: its own sectors are then read by themselves. */
        const uint8_t *data = pack->window && !copy ? windowed(pack, sector) : NULL;
        if(data) {
            have = pack->window_at + pack->window_have - sector;
            if(have > most) have = most;
            if(have > left) have = left;
        } else {
            have = left < most ? left : most;
            for(uint32_t at = 0; at < have;) {
                uint32_t run = have - at < KUI_PACK_RUN ? have - at : KUI_PACK_RUN;
                if(!pack->read(pack->ctx, copy, sector + at, run, piece + at * KUI_PACK_SECTOR)) return KUI_PACK_READ;
                at += run;
            }
            data = piece;
        }
        uint32_t bytes = have * KUI_PACK_SECTOR;
        if(bytes > entry->bytes - done) bytes = entry->bytes - done;
        crc = kui_crc32(crc, data, bytes);
        if(take && !take(ctx, data, bytes)) return KUI_PACK_STOPPED;
        done += bytes;
        sector += have;
    }
    return crc == entry->crc32 ? KUI_PACK_OK : KUI_PACK_CHECKSUM;
}
