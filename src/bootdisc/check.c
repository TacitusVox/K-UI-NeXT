/* SPDX-License-Identifier: GPL-3.0-only */
#include "check.h"
#include "kui/core.h"
#include "kui/storage_policy.h"
#include <string.h>

typedef uint32_t __attribute__((may_alias)) word;

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

unsigned kui_boot_port_at(unsigned filter, unsigned attempt) {
    static const uint8_t order[] = {KUI_STORAGE_SCI, KUI_STORAGE_SCIF, KUI_STORAGE_IDE};
    if(filter == KUI_STORAGE_AUTO)
        return attempt < sizeof(order) ? order[attempt] : KUI_STORAGE_AUTO;
    return filter < KUI_STORAGE_AUTO && attempt == 0 ? filter : KUI_STORAGE_AUTO;
}

/* kui_runtime_header()'s rules, with this disc's two limits. */
enum kui_boot_fault kui_boot_header_check(const uint8_t header[KUI_BOOT5_HEADER_BYTES],
    uint64_t file_bytes, struct kui_boot_header *out) {
    memset(out, 0, sizeof(*out));
    if(memcmp(header, "KUIRUN1\0", 8) || le32(header + 12) != KUI_BOOT5_HEADER_BYTES ||
       le32(header + 36) || le32(header + 56)) return KUI_BOOT_FAULT_NOT_KUI;
    if(kui_crc32(0, header, 60) != le32(header + 60)) return KUI_BOOT_FAULT_CHECKSUM;
    if(le32(header + 8) != 1u || le32(header + 20) != 0x8c010000u ||
       le32(header + 24) != 0x8c010000u) return KUI_BOOT_FAULT_NOT_KUI;
    uint32_t bytes = le32(header + 16), memory = le32(header + 28);
    if(bytes > KUI_BOOT5_MAX_PAYLOAD || memory > KUI_BOOT5_MAX_MEMORY) return KUI_BOOT_FAULT_TOO_BIG;
    if(bytes < 4 || bytes % 4 || memory < bytes || memory % 4 ||
       file_bytes != (uint64_t)KUI_BOOT5_HEADER_BYTES + bytes) return KUI_BOOT_FAULT_NOT_KUI;
    for(unsigned i = 40; i < 52; ++i)
        if(!((header[i] >= '0' && header[i] <= '9') || (header[i] >= 'a' && header[i] <= 'f')))
            return KUI_BOOT_FAULT_NOT_KUI;
    if(le32(header + 52)) return KUI_BOOT_FAULT_NOT_KUI;
    out->payload_bytes = bytes;
    out->memory_bytes = memory;
    out->crc32 = le32(header + 32);
    memcpy(out->build, header + 40, 12);
    return KUI_BOOT_FAULT_NONE;
}

void kui_boot_scan_begin(struct kui_boot_scan *scan) {
    memset(scan, 0, sizeof(*scan));
}

/* The transport record as a program is built with it: both names, version 1,
 * "any port" and its complement (kui_storage_patch_boot()'s test). One load
 * a word; the other four words are looked at where the first name stands. */
void kui_boot_scan_add(struct kui_boot_scan *scan, const uint8_t *payload,
    uint32_t available, uint32_t total) {
    if(available > total) available = total;
    if(available > scan->summed) {
        scan->crc = kui_crc32(scan->crc, payload + scan->summed, available - scan->summed);
        scan->summed = available;
    }
    /* A record's five words must all be in memory before it is judged. */
    uint32_t limit = available >= 20u ? (available - 20u) / 4u * 4u + 4u : 0u;
    const word *words = (const word *)payload;
    for(uint32_t at = scan->searched; at < limit; at += 4u) {
        const word *w = words + at / 4u;
        if(w[0] != KUI_STORAGE_BOOT_MAGIC1) continue;
        if(w[1] != KUI_STORAGE_BOOT_MAGIC2 || w[2] != 1u || w[3] != KUI_STORAGE_AUTO ||
           w[4] != ~(uint32_t)KUI_STORAGE_AUTO) continue;
        if(!scan->transport_records++) scan->transport_at = at;
    }
    if(limit > scan->searched) scan->searched = limit;
    /* The same for the origin record's thirteen words. */
    uint32_t record = KUI_BOOT_ORIGIN_WORDS * 4u;
    limit = available >= record ? (available - record) / 4u * 4u + 4u : 0u;
    for(uint32_t at = scan->origin_searched; at < limit; at += 4u) {
        const word *w = words + at / 4u;
        if(w[0] != KUI_BOOT_ORIGIN_MAGIC1 || !kui_boot_origin_blank(w)) continue;
        if(!scan->origin_records++) {
            scan->origin_at = at;
            scan->role = w[3];
        }
    }
    if(limit > scan->origin_searched) scan->origin_searched = limit;
}

enum kui_boot_fault kui_boot_scan_role(const struct kui_boot_scan *scan, enum kui_boot_role wanted) {
    if(wanted == KUI_BOOT_ROLE_KUI)
        return scan->origin_records ? KUI_BOOT_FAULT_BOOT_PROGRAM : KUI_BOOT_FAULT_NONE;
    return scan->origin_records == 1u && scan->role == (unsigned)wanted ?
        KUI_BOOT_FAULT_NONE : KUI_BOOT_FAULT_WRONG_ROLE;
}

struct kui_boot_origin *kui_boot_scan_origin(const struct kui_boot_scan *scan, uint8_t *payload) {
    return scan->origin_records == 1u ? (struct kui_boot_origin *)(void *)(payload + scan->origin_at) : NULL;
}

void kui_boot_origin_fill(struct kui_boot_origin *record, enum kui_boot_origin_kind origin,
    enum kui_boot_request request, uint32_t buttons) {
    if(!record) return;
    word *w = (word *)(void *)record;
    w[4] = origin;
    w[5] = request;
    w[8] = buttons;
    w[12] = kui_boot_origin_check(w);
}

enum kui_boot_fault kui_boot_scan_end(const struct kui_boot_scan *scan,
    const struct kui_boot_header *header, bool legacy) {
    if(scan->summed != header->payload_bytes || scan->crc != header->crc32)
        return KUI_BOOT_FAULT_CHECKSUM;
    if(scan->transport_records == 1u || (legacy && !scan->transport_records))
        return KUI_BOOT_FAULT_NONE;
    return KUI_BOOT_FAULT_NO_RECORD;
}

void kui_boot_origin_log(struct kui_boot_origin *record, uint32_t address, uint32_t bytes, uint32_t crc) {
    if(!record) return;
    word *w = (word *)(void *)record;
    w[9] = address;
    w[10] = bytes;
    w[11] = crc;
    w[12] = kui_boot_origin_check(w);
}

void kui_boot_origin_pack(struct kui_boot_origin *record, enum kui_boot_pack pack, enum kui_boot_target target) {
    if(!record) return;
    word *w = (word *)(void *)record;
    w[6] = pack;
    w[7] = target;
    w[12] = kui_boot_origin_check(w);
}

void kui_boot_scan_patch(const struct kui_boot_scan *scan, uint8_t *payload, unsigned transport) {
    if(scan->transport_records != 1u || transport >= KUI_STORAGE_AUTO) return;
    word *w = (word *)(payload + scan->transport_at);
    w[3] = transport;
    w[4] = ~(uint32_t)transport;
}
