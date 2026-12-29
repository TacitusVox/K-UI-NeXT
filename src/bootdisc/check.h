/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_CHECK_H
#define KUI_BOOTDISC_CHECK_H
/* The loader's rules for a program package, free of the console so that
 * tests/test_boot5_check.c can run them. */
#include "kui/boot_fault.h"
#include "kui/boot_origin.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KUI_BOOT5_HEADER_BYTES 64u
/* The format has no limit of its own below these. K-UI's 4,011,260 bytes
 * stand 183,044 bytes below the 4 MiB that the version 4 disc allows. */
#define KUI_BOOT5_MAX_PAYLOAD (8u * 1024u * 1024u)
#define KUI_BOOT5_MAX_MEMORY (14u * 1024u * 1024u)
#define KUI_BOOT5_PIECE 131072u
/* Getting over a failed read: each file is read at most twice, and a card
 * that answered is given up to five whole start sequences. */
#define KUI_BOOT5_FILE_READS 2u
#define KUI_BOOT5_CARD_STARTS 5u

/* The ports in the order they are asked. On Auto the card port (SCI) comes
 * first, then the serial adapter (SCIF), then IDE: the owner's order of
 * 25 December 2026. Version 4 asks the serial adapter first, which costs
 * about 0.29 s at every start on a console without one. Returns
 * KUI_STORAGE_AUTO after the last port, as kui_boot_transport_at(). */
unsigned kui_boot_port_at(unsigned filter, unsigned attempt);

struct kui_boot_header {
    uint32_t payload_bytes, memory_bytes, crc32;
    char build[13];
};
/* header: the file's first 64 bytes. NOT_KUI, TOO_BIG, CHECKSUM or NONE. */
enum kui_boot_fault kui_boot_header_check(const uint8_t header[KUI_BOOT5_HEADER_BYTES],
    uint64_t file_bytes, struct kui_boot_header *out);

/* Checksum and record search over a payload that arrives in pieces. */
struct kui_boot_scan {
    uint32_t crc, summed, searched;
    uint32_t transport_at;
    unsigned transport_records;
    /* Origin records as a file carries them: blank, with their role. */
    uint32_t origin_searched, origin_at;
    unsigned origin_records, role;
};
void kui_boot_scan_begin(struct kui_boot_scan *scan);
/* payload: the whole payload's first byte, at a multiple of four.
 * available: how many of its bytes are in memory now. total: its size. */
void kui_boot_scan_add(struct kui_boot_scan *scan, const uint8_t *payload,
    uint32_t available, uint32_t total);
/* After the last piece. CHECKSUM, NO_RECORD or NONE; with legacy, a program
 * without any transport record is taken (the SCIF rule of version 4). */
enum kui_boot_fault kui_boot_scan_end(const struct kui_boot_scan *scan,
    const struct kui_boot_header *header, bool legacy);
/* Which program this is, by its origin record, against the one the file's
 * name stands for. K-UI carries none: BOOT_PROGRAM for a boot program where
 * K-UI belongs, WRONG_ROLE for anything else in a boot program's place. */
enum kui_boot_fault kui_boot_scan_role(const struct kui_boot_scan *scan, enum kui_boot_role wanted);
/* The loaded copy's record, to be filled in; NULL for K-UI. */
struct kui_boot_origin *kui_boot_scan_origin(const struct kui_boot_scan *scan, uint8_t *payload);
/* Fill in who starts the program and what for, and seal the record. */
void kui_boot_origin_fill(struct kui_boot_origin *record, enum kui_boot_origin_kind origin,
    enum kui_boot_request request, uint32_t buttons);
/* A log handed over in memory (2.10): where it lies, its length and its
 * checksum. Seals the record again. */
#define KUI_BOOT_LOG_ADDRESS 0x8cd00000u
#define KUI_BOOT_LOG_MAX 115500u
void kui_boot_origin_log(struct kui_boot_origin *record, uint32_t address, uint32_t bytes, uint32_t crc);
/* Where the K-UI folder is read from and which folder it is for (2.9). Seals
 * the record again. */
void kui_boot_origin_pack(struct kui_boot_origin *record, enum kui_boot_pack pack, enum kui_boot_target target);
/* Tell the loaded program its port. Only after kui_boot_scan_end. */
void kui_boot_scan_patch(const struct kui_boot_scan *scan, uint8_t *payload, unsigned transport);
#endif
