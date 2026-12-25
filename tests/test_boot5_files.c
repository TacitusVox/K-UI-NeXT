/* SPDX-License-Identifier: GPL-3.0-only */
/* The loader's own checks (src/bootdisc/check.c) on real program files:
 *     test_boot5_files <file> <kui|disc|tools> <expected fault name>
 * The file passes through in the loader's pieces, as on the console. */
#include "load.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    assert(argc == 4);
    enum kui_boot_role wanted = !strcmp(argv[2], "disc") ? KUI_BOOT_ROLE_DISC :
        !strcmp(argv[2], "tools") ? KUI_BOOT_ROLE_TOOLS : KUI_BOOT_ROLE_KUI;
    FILE *in = fopen(argv[1], "rb");
    assert(in && !fseek(in, 0, SEEK_END));
    long size = ftell(in);
    assert(size > (long)KUI_BOOT5_HEADER_BYTES && !fseek(in, 0, SEEK_SET));
    uint8_t *file = aligned_alloc(32, ((size_t)size + 31u) & ~(size_t)31u);
    assert(file && fread(file, 1, (size_t)size, in) == (size_t)size);
    fclose(in);
    struct kui_boot_header header;
    enum kui_boot_fault fault = kui_boot_header_check(file, (uint64_t)size, &header);
    unsigned records = 0, origins = 0;
    if(fault == KUI_BOOT_FAULT_NONE) {
        /* The payload at a multiple of four, as the loader holds it. */
        uint8_t *payload = aligned_alloc(32, (header.payload_bytes + 31u) & ~31u);
        assert(payload);
        memcpy(payload, file + KUI_BOOT5_HEADER_BYTES, header.payload_bytes);
        struct kui_boot_scan scan;
        kui_boot_scan_begin(&scan);
        for(uint32_t have = 0; have < header.payload_bytes;) {
            have += header.payload_bytes - have < KUI_BOOT5_PIECE ? header.payload_bytes - have : KUI_BOOT5_PIECE;
            kui_boot_scan_add(&scan, payload, have, header.payload_bytes);
        }
        fault = kui_boot_scan_end(&scan, &header, false);
        if(fault == KUI_BOOT_FAULT_NONE) fault = kui_boot_scan_role(&scan, wanted);
        records = scan.transport_records;
        origins = scan.origin_records;
        if(fault == KUI_BOOT_FAULT_NONE) {
            /* What the loader writes into the loaded copy stays inside its two records. */
            uint8_t *before = malloc(header.payload_bytes);
            assert(before);
            memcpy(before, payload, header.payload_bytes);
            struct kui_boot_origin *origin = kui_boot_scan_origin(&scan, payload);
            assert((origin != NULL) == (wanted != KUI_BOOT_ROLE_KUI));
            kui_boot_scan_patch(&scan, payload, 1);
            if(origin) {
                kui_boot_origin_fill(origin, KUI_BOOT_ORIGIN_MENU, KUI_BOOT_REQUEST_SAVE_LOG, KUI_BOOT_ORIGIN_X);
                kui_boot_origin_log(origin, KUI_BOOT_LOG_ADDRESS, 100, 0x12345678u);
                assert(kui_boot_origin_valid((const uint32_t *)(const void *)origin) && origin->role == (uint32_t)wanted);
            }
            for(uint32_t at = 0; at < header.payload_bytes; at++) if(payload[at] != before[at])
                assert((at >= scan.transport_at && at < scan.transport_at + 20u) ||
                    (origin && at >= scan.origin_at && at < scan.origin_at + 4u * KUI_BOOT_ORIGIN_WORDS));
            free(before);
        }
        free(payload);
    }
    printf("%s as %s: %s; %ld bytes, build %s, %u port record(s), %u origin record(s)\n", argv[1], argv[2],
        kui_boot_fault_name(fault), size, fault == KUI_BOOT_FAULT_NOT_KUI ? "-" : header.build, records, origins);
    free(file);
    if(strcmp(kui_boot_fault_name(fault), argv[3])) {
        printf("FAIL: expected %s\n", argv[3]);
        return 1;
    }
    return 0;
}
