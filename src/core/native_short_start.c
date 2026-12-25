/* SPDX-License-Identifier: GPL-3.0-only */
/* The short start's reviewed rows (docs/cdda-4-wheel-thunder-study.md,
 * sections 1, 2.1 and 5). K-UI's objects only; no reader's recipe compiles
 * this file. */
#include "kui/native_short_start.h"
#include "kui/retail_image.h"
#include "kui/retail_loader_layout.h"
#include <string.h>

/* 4 Wheel Thunder: 4WT.BIN ends with 32,768 bytes of a boot sector that the
 * game never uses. */
#define FWT_UNUSED_BYTES 32768u
#define FWT_EU_FILE_BYTES 3662048u
#define FWT_US_FILE_BYTES 3661856u
_Static_assert(FWT_US_FILE_BYTES-FWT_UNUSED_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    FWT_EU_FILE_BYTES-FWT_UNUSED_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    FWT_US_FILE_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && FWT_US_FILE_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX &&
    FWT_EU_FILE_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && FWT_EU_FILE_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "short start within K-UI's boot program limits");
static const struct kui_native_short_start rows[]={
    {"T-9706D-50","V1.002","E","4WT.BIN",UINT32_C(0x409c7928),FWT_EU_FILE_BYTES,FWT_EU_FILE_BYTES-FWT_UNUSED_BYTES,
     {0xfd,0xde,0x61,0x98,0x90,0x1e,0x5a,0xd7,0xa0,0x19,0x69,0xd4,0x70,0x5b,0xb0,0x9d,
      0x42,0xe2,0xf8,0x6b,0xfe,0x2b,0xb0,0x51,0xbd,0x8a,0xd4,0xec,0x9e,0x90,0x50,0x9d}},
    {"T-9708N","V1.002","U","4WT.BIN",UINT32_C(0x2674e3cf),FWT_US_FILE_BYTES,FWT_US_FILE_BYTES-FWT_UNUSED_BYTES,
     {0x0f,0x51,0x36,0xa1,0x63,0x4d,0xef,0x80,0x45,0xb2,0xe2,0x8b,0x6f,0x62,0x73,0xd7,
      0xd0,0x5e,0x35,0x1e,0xd1,0x27,0x3a,0xaf,0x13,0x71,0xbd,0xdf,0xa6,0xbf,0xb2,0x5f}},
};
const struct kui_native_short_start *kui_native_short_start_candidate(const struct kui_game_metadata *m,
    uint32_t ip_crc32) {
    if(!m || !m->ip_valid || !m->boot_valid || !m->native_gd || m->windows_ce)return NULL;
    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(!strcmp(m->product,rows[i].product) && !strcmp(m->version,rows[i].version) &&
           !strcmp(m->region,rows[i].region) && !strcmp(m->bootfile,rows[i].bootfile) &&
           m->boot_bytes==rows[i].file_bytes && ip_crc32==rows[i].ip_crc32)return &rows[i];
    return NULL;
}
bool kui_native_short_start_program(const struct kui_native_short_start *row,
    uint32_t bytes,const uint8_t sha256[32]) {
    return row && sha256 && bytes==row->program_bytes && !memcmp(sha256,row->program_sha256,32u);
}
