/* SPDX-License-Identifier: GPL-3.0-only */
/* The Windows CE stage's own admission code, for tests/test_wince_boot_audit.c.
 * wince_boot_audit_stage.inc is cut verbatim out of src/loader/retail_stage.c
 * by tests/test_wince_boot_audit.py: the IP flag, the sector loader with its
 * raw header checks, the kernel search and ce_load. It runs at the console's
 * own addresses, which the audit has mapped, and reads the disc through the
 * prepared launch map, as the stage does. Around it, only the display, the
 * stop screen and the card are replaced; main_part repeats the order of
 * kui_retail_stage_main. */
#include "wince_boot_audit.h"
#include <setjmp.h>
#include <string.h>
#include "kui/ce_load_plan.h"
#include "kui/retail_loader_layout.h"
#include "kui/storage.h"
#include "../src/loader/retail_boot.h"

/* The stage's decoder and reader with the module's 96-slot map
 * (tests/retail_image_map96.c). */
enum kui_game_result kui_map96_manifest_decode(const uint8_t [KUI_RETAIL_IMAGE_WIRE_BYTES], struct kui_retail_manifest *);
enum kui_game_result kui_map96_image_init(struct kui_retail_image *, const struct kui_retail_manifest *,
    int (*)(void *, uint32_t, uint8_t [512]), void *);
enum kui_game_result kui_map96_image_read(struct kui_retail_image *, uint32_t, uint32_t,
    enum kui_game_sector_format, void *, size_t);

static struct audit_stage *S;
static jmp_buf stop;
static struct kui_retail_manifest manifest;
static struct kui_retail_image image;
static uint8_t wire_copy[KUI_RETAIL_MAP_BYTES];
static int boot_cooked;
static uint32_t source_boot_crc;
#define BOOT_CHUNK_SECTORS 16u
static uint8_t raw_boot[BOOT_CHUNK_SECTORS * KUI_GAME_RAW_BYTES];
static struct { int unused; } display;

static void stopped(const char *message, uint32_t detail) {
    snprintf(S->stop, sizeof(S->stop), "%s (%08x)", message, detail);
    longjmp(stop, 1);
}
#define retail_display_restore(display) ((void)(display))
#define retail_display_line(text) ((void)(text))
#define retail_display_hex(text, value) ((void)(text), (void)(value))
#define retail_display_values(text, values, count) ((void)(text), (void)(values), (void)(count))
#define retail_display_progress(done, all) ((void)(done), (void)(all))
static void select_resident(void) { S->standard_reader = 1; }
static void read_sectors(uint32_t lba, uint32_t count, enum kui_game_sector_format format, void *out) {
    size_t bytes = format == KUI_GAME_SECTOR_RAW ? KUI_GAME_RAW_BYTES : KUI_GAME_DATA_BYTES;
    enum kui_game_result result = kui_map96_image_read(&image, lba, count, format, out, (size_t)count * bytes);
    if(result != KUI_GAME_OK) stopped("IMAGE READ FAILED", (uint32_t)result);
}
#include "wince_boot_audit_stage.inc"

static void main_part(void) {
    enum kui_game_result result = kui_map96_manifest_decode(wire_copy, &manifest);
    if(result != KUI_GAME_OK) stopped("INVALID RETAIL MAP", (uint32_t)result);
    if(manifest.boot_bytes < KUI_RETAIL_TRAMPOLINE_BYTES || manifest.boot_bytes > KUI_RETAIL_EXEC_MAX_BYTES ||
       (!(manifest.flags & KUI_RETAIL_IMAGE_CD) && manifest.session_lba < 45000))
        stopped("UNSUPPORTED BOOT LAYOUT", manifest.boot_bytes);
    result = kui_map96_image_init(&image, &manifest, S->read, S->card);
    if(result != KUI_GAME_OK) stopped("IMAGE READER INIT FAILED", (uint32_t)result);
    uint8_t *ip = (uint8_t *)(uintptr_t)KUI_RETAIL_IP_ADDRESS;
    read_sectors(manifest.session_lba, 16, KUI_GAME_SECTOR_MODE1, ip);
    uint32_t crc = kui_retail_crc32(0, ip, KUI_RETAIL_IP_BYTES);
    if(crc != manifest.ip_crc32) stopped("IP CHECKSUM CHANGED", crc);
    uint32_t boot_end = manifest.boot_lba + (manifest.boot_bytes + 2047u) / 2048u;
    for(uint32_t i = 0; i < manifest.track_count; i++) {
        const struct kui_retail_track *t = &manifest.slots[i].track;
        if(t->end_lba > manifest.boot_lba && t->start_lba < boot_end &&
           kui_retail_track_sector_bytes(t) == KUI_GAME_DATA_BYTES) boot_cooked = 1;
    }
    S->exec_bytes = ce_load(ip);
    if((boot_cooked || (manifest.flags & KUI_RETAIL_IMAGE_BOOT_CRC)) && source_boot_crc != manifest.boot_crc32)
        stopped("EXECUTABLE CHECKSUM CHANGED", source_boot_crc);
    if(manifest.flags & KUI_RETAIL_IMAGE_SCRAMBLED) stopped("SCRAMBLED WINDOWS CE BOOT IS UNSUPPORTED", 0);
    /* Bootstrap 2 runs with this flag cleared (kui_retail_stage_main). */
    ip[0xfcu] &= (uint8_t)~0x20u;
}
int audit_stage_run(const uint8_t *wire, struct audit_stage *stage) {
    S = stage;
    memset(&manifest, 0, sizeof(manifest)); memset(&image, 0, sizeof(image));
    memset(ce_kernel, 0, sizeof(ce_kernel));
    boot_cooked = 0; source_boot_crc = 0; stage->standard_reader = 0; stage->stop[0] = 0;
    stage->map_bytes = sizeof(struct kui_retail_manifest);
    memcpy(wire_copy, wire, sizeof(wire_copy));
    if(setjmp(stop)) return 0;
    main_part();
    stage->tracks = manifest.track_count; stage->extents = manifest.extent_count;
    memcpy(stage->kernel, ce_kernel, sizeof(ce_kernel));
    stage->blocks_read = (uint32_t)image.blocks_read;
    return 1;
}
