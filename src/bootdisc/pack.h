/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_PACK_H
#define KUI_BOOTDISC_PACK_H
/* The K-UI folder on the boot disc (docs/boot-disc-plan.md 2.9): one block
 * of 2,048-byte sectors, written by tools/pack_boot_disc.py, stored twice on
 * the disc. Free of the console: tests/test_boot5_pack.c runs it. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KUI_PACK_SECTOR 2048u
#define KUI_PACK_MAX_BYTES (64u * 1024u * 1024u)
#define KUI_PACK_MAX_FILES 512u
#define KUI_PACK_PATH 80u
#define KUI_PACK_HEAD 128u
#define KUI_PACK_RUN 16u        /* sectors in one drive command, as measured on 25 December 2026 */

struct kui_pack_info {
    uint32_t bytes, files;
    char build[13];             /* K-UI's */
    char made[24];              /* "26 Dec 2026 20:23 CST" */
};
struct kui_pack_entry {
    char path[KUI_PACK_PATH];   /* under KUI/, ends in a zero */
    uint32_t offset, bytes, crc32;
};
_Static_assert(sizeof(struct kui_pack_entry) == 92u, "the table's entries as they are stored");

/* Whole sectors, counted from the pack's first one, of copy 0 or 1. */
/* True when the drive did not end a command: it may still write into the
 * buffer of that read, which is then never given back. */
typedef bool (*kui_pack_stuck_fn)(void);
typedef bool (*kui_pack_read_fn)(void *ctx, unsigned copy, uint32_t sector, unsigned sectors, void *out);
struct kui_pack {
    struct kui_pack_info info;
    struct kui_pack_entry *entries;     /* free(): kui_pack_close() */
    kui_pack_read_fn read;
    kui_pack_stuck_fn stuck;    /* may be NULL */
    void *ctx;
    unsigned copies;            /* where to look: 1 or 2 */
    /* Reading in long runs: see kui_pack_window(). */
    uint8_t *window;
    uint32_t window_sectors, window_at, window_have;
    unsigned second;            /* files taken from the second copy so far */
};
/* The head and the table, from the first copy whose checksums are right.
 * room: the bytes there are, 0 when unknown. NULL, or why not. */
const char *kui_pack_open(struct kui_pack *pack, kui_pack_read_fn read, kui_pack_stuck_fn stuck, void *ctx,
    unsigned copies, uint32_t room);
/* free() for a buffer that kui_pack_read_fn was given. */
void kui_pack_free(const struct kui_pack *pack, void *buffer);
void kui_pack_close(struct kui_pack *pack);
const struct kui_pack_entry *kui_pack_find(const struct kui_pack *pack, const char *path);
/* A buffer to read ahead into, so that small files that lie side by side
 * are one run on the disc. Without it every piece is a read of its own. */
bool kui_pack_window(struct kui_pack *pack, uint32_t bytes);

/* One file, piece by piece and in order, checked at its end. take() gets
 * each piece; false from it ends the read. copy: which copy to read. */
enum kui_pack_result { KUI_PACK_OK, KUI_PACK_READ, KUI_PACK_CHECKSUM, KUI_PACK_STOPPED };
typedef bool (*kui_pack_take_fn)(void *ctx, const uint8_t *data, uint32_t bytes);
enum kui_pack_result kui_pack_file(struct kui_pack *pack, const struct kui_pack_entry *entry, unsigned copy,
    kui_pack_take_fn take, void *ctx, uint8_t *piece, uint32_t piece_bytes);
#endif
