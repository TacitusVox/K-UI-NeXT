/* SPDX-License-Identifier: GPL-3.0-only */
/* Direct start's reviewed rows (docs/cdda-f2-handover-spec.md, 5.1 and 5.2;
 * docs/cdda-looney-tunes-round-a-spec.md, 2.1;
 * docs/cdda-rogue-spear-study.md, 6.3;
 * docs/cdda-speed-devils-online-study.md, 9.2 and 9.5;
 * docs/pack-quake3-cdda-spec.md, 5.1).
 * K-UI's objects only; no reader's recipe compiles this file. */
#include "kui/native_direct_start.h"
#include "kui/retail_image.h"
#include "kui/retail_loader_layout.h"
#include <string.h>

/* Unreal Tournament (US, T15125N): 1ST_READ.BIN is a launcher; UTDC.BIN in
 * the root directory is the game program. */
#define UT_US_TARGET "UTDC.BIN"
#define UT_US_TARGET_BYTES 2609020u
#define UT_US_LAUNCHER_BYTES 170208u
/* A row's target is a boot program K-UI can start, and its name fits the
 * boot file fields it is copied into. */
_Static_assert(UT_US_TARGET_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    UT_US_TARGET_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && UT_US_TARGET_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "direct start target within K-UI's boot program limits");
_Static_assert(sizeof(UT_US_TARGET)<=sizeof(((struct kui_game_metadata *)0)->bootfile) &&
    sizeof(UT_US_TARGET)<=sizeof(((struct kui_retail_manifest *)0)->bootfile) && sizeof(UT_US_TARGET)<=17u,
    "direct start target name fits the boot file fields");
/* Looney Tunes Space Race (EU, T15108D V1.001): 1ST_READ.BIN is a launcher;
 * SPACERACE.BIN in the root directory is the game program. */
#define LT_EU_TARGET "SPACERACE.BIN"
#define LT_EU_TARGET_BYTES 2217196u
#define LT_EU_LAUNCHER_BYTES 108344u
_Static_assert(LT_EU_TARGET_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    LT_EU_TARGET_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && LT_EU_TARGET_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "direct start target within K-UI's boot program limits");
_Static_assert(sizeof(LT_EU_TARGET)<=sizeof(((struct kui_game_metadata *)0)->bootfile) &&
    sizeof(LT_EU_TARGET)<=sizeof(((struct kui_retail_manifest *)0)->bootfile) && sizeof(LT_EU_TARGET)<=17u,
    "direct start target name fits the boot file fields");
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
/* Rogue Spear (EU, T45002D-05 V1.001): 1ST_READ.BIN is a launcher;
 * RELEASE.BIN in the root directory is the game program. */
#define RS_EU_TARGET "RELEASE.BIN"
#define RS_EU_TARGET_BYTES 3215524u
#define RS_EU_LAUNCHER_BYTES 169120u
_Static_assert(RS_EU_TARGET_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    RS_EU_TARGET_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && RS_EU_TARGET_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "direct start target within K-UI's boot program limits");
_Static_assert(sizeof(RS_EU_TARGET)<=sizeof(((struct kui_game_metadata *)0)->bootfile) &&
    sizeof(RS_EU_TARGET)<=sizeof(((struct kui_retail_manifest *)0)->bootfile) && sizeof(RS_EU_TARGET)<=17u,
    "direct start target name fits the boot file fields");
#endif
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
/* Quake III Arena (US, MK-51061 V0.800): 1ST_READ.BIN is a launcher for the
 * films and the game; Q3_USA.BIN in the folder QUAKE3 is the game program. */
#define Q3_US_TARGET "Q3_USA.BIN"
#define Q3_US_TARGET_BYTES 1316164u
#define Q3_US_LAUNCHER_BYTES 98692u
#define Q3_US_FOLDER "QUAKE3"
_Static_assert(Q3_US_TARGET_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    Q3_US_TARGET_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && Q3_US_TARGET_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "direct start target within K-UI's boot program limits");
_Static_assert(sizeof(Q3_US_TARGET)<=sizeof(((struct kui_game_metadata *)0)->bootfile) &&
    sizeof(Q3_US_TARGET)<=sizeof(((struct kui_retail_manifest *)0)->bootfile) && sizeof(Q3_US_TARGET)<=17u &&
    sizeof(Q3_US_FOLDER)<=17u,
    "direct start target name fits the boot file fields");
#endif
/* Speed Devils Online (US, T17718N V1.002): 1ST_READ.BIN is a launcher;
 * SDO.BIN in the root directory is the game program. */
#define SDO_US_TARGET "SDO.BIN"
#define SDO_US_TARGET_BYTES 1523980u
#define SDO_LAUNCHER_BYTES 506932u
_Static_assert(SDO_US_TARGET_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    SDO_US_TARGET_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && SDO_US_TARGET_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "direct start target within K-UI's boot program limits");
_Static_assert(sizeof(SDO_US_TARGET)<=sizeof(((struct kui_game_metadata *)0)->bootfile) &&
    sizeof(SDO_US_TARGET)<=sizeof(((struct kui_retail_manifest *)0)->bootfile) && sizeof(SDO_US_TARGET)<=17u,
    "direct start target name fits the boot file fields");
/* Speed Devils Online (EU, T17713D 50 V1.003): the same launcher, and its own
 * SDO.BIN. */
#define SDO_EU_TARGET "SDO.BIN"
#define SDO_EU_TARGET_BYTES 1524332u
_Static_assert(SDO_EU_TARGET_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    SDO_EU_TARGET_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && SDO_EU_TARGET_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "direct start target within K-UI's boot program limits");
/* Looney Tunes Space Race (US, T15116N V1.000): the European disc's launcher,
 * and its own SPACERACE.BIN. */
#define LT_US_TARGET "SPACERACE.BIN"
#define LT_US_TARGET_BYTES 2225388u
_Static_assert(LT_US_TARGET_BYTES>=KUI_RETAIL_TRAMPOLINE_BYTES &&
    LT_US_TARGET_BYTES<=KUI_RETAIL_EXEC_MAX_BYTES && LT_US_TARGET_BYTES<=KUI_RETAIL_IMAGE_BOOT_MAX,
    "direct start target within K-UI's boot program limits");
static const struct kui_native_direct_start rows[]={
    {"T15125N","V1.000","U",UINT32_C(0xfe2b9b73),UT_US_LAUNCHER_BYTES,
     {0x3b,0xc9,0x93,0xb6,0xb4,0x80,0xfe,0xeb,0xbc,0x83,0xd1,0xd6,0xc9,0x28,0x75,0x8c,
      0xd6,0xee,0x0d,0xb8,0x29,0xf5,0x52,0xdd,0x0e,0xb6,0x58,0xc0,0x2a,0xa8,0x6c,0x90},
     UT_US_TARGET,UT_US_TARGET_BYTES,
     {0x7d,0xa4,0x38,0x73,0x4a,0xb6,0x9a,0xa8,0x23,0x03,0x3d,0xa4,0x3d,0xca,0xda,0x5c,
      0x2f,0x7a,0x28,0x1f,0x7e,0x07,0x8d,0x20,0x18,0x9d,0x73,0x73,0xa7,0x10,0xad,0xb3},NULL},
    {"T15108D","V1.001","E",UINT32_C(0xe52f29a4),LT_EU_LAUNCHER_BYTES,
     {0xb1,0x94,0x80,0x18,0xc9,0xdf,0x00,0xe0,0x58,0x16,0x27,0x8f,0x49,0xa3,0x44,0x80,
      0xbb,0x38,0xe5,0x4c,0x0d,0xa8,0x53,0x54,0xbf,0x09,0x4b,0xbe,0x80,0x90,0xfb,0xc7},
     LT_EU_TARGET,LT_EU_TARGET_BYTES,
     {0x91,0x83,0xb3,0x40,0xdf,0x1c,0x14,0x26,0xfc,0x6f,0x3f,0xcd,0x98,0xe1,0x5e,0xd5,
      0x62,0x3c,0xb2,0x28,0xb4,0xf8,0x46,0xf9,0x5b,0x8b,0x34,0xcd,0xb8,0xb9,0x5c,0x10},NULL},
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    {"T45002D-05","V1.001","E",UINT32_C(0x61798ecf),RS_EU_LAUNCHER_BYTES,
     {0x08,0x54,0x77,0x57,0x33,0xe5,0xb0,0xe5,0x82,0x4c,0x38,0x22,0x91,0xd8,0xe3,0x4c,
      0x1a,0xbf,0x95,0xc6,0xcd,0xa4,0x82,0xfc,0x25,0x94,0xd1,0x89,0x7e,0xe3,0x22,0xcc},
     RS_EU_TARGET,RS_EU_TARGET_BYTES,
     {0xd9,0x21,0x1e,0x59,0x3e,0xd3,0x76,0xaa,0x9f,0x65,0x5b,0x22,0x06,0x9f,0xff,0xde,
      0xb8,0x84,0xe2,0x92,0x23,0xaf,0xba,0x2e,0x01,0x80,0xbd,0x07,0xe8,0x81,0x12,0x1d},NULL},
#endif
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
    {"MK-51061","V0.800","U",UINT32_C(0x6fda226e),Q3_US_LAUNCHER_BYTES,
     {0x5c,0x75,0x06,0x85,0x7f,0xde,0xa9,0x06,0x2a,0xe3,0x22,0xdd,0x20,0xbb,0x46,0x91,
      0xca,0x5b,0xce,0xe1,0xe0,0x66,0xe9,0x00,0x29,0x66,0x6e,0xb5,0xc9,0x94,0xf0,0x88},
     Q3_US_TARGET,Q3_US_TARGET_BYTES,
     {0x42,0xb4,0x0b,0x4f,0x2e,0x94,0xb5,0x6f,0x16,0xd8,0x1f,0xbb,0x13,0x29,0x87,0xa4,
      0x8f,0x23,0x1a,0x5d,0x02,0x96,0x2d,0x04,0x98,0xe8,0xe5,0xa9,0x17,0xcd,0xd5,0xae},Q3_US_FOLDER},
#endif
    {"T17718N","V1.002","U",UINT32_C(0xa42e7ba7),SDO_LAUNCHER_BYTES,
     {0x6c,0x71,0x11,0x6a,0x39,0xce,0x47,0x5d,0x30,0x82,0xf0,0x51,0x91,0xfb,0x7a,0xaf,
      0x45,0x4e,0x1a,0xc9,0xaf,0xff,0x6b,0x18,0xa2,0xd3,0x1e,0x48,0xce,0x4c,0xfb,0xfb},
     SDO_US_TARGET,SDO_US_TARGET_BYTES,
     {0xaf,0x48,0xce,0x1f,0xf6,0xd7,0xc9,0x82,0xc5,0xd6,0x28,0xbf,0x7e,0x9a,0x81,0xa4,
      0xac,0x25,0xe8,0xe4,0xa8,0x70,0x01,0xf5,0x81,0x02,0xfe,0x8a,0xa7,0xc8,0x08,0xd5},NULL},
    {"T17713D 50","V1.003","E",UINT32_C(0xe37fd8cd),SDO_LAUNCHER_BYTES,
     {0x6c,0x71,0x11,0x6a,0x39,0xce,0x47,0x5d,0x30,0x82,0xf0,0x51,0x91,0xfb,0x7a,0xaf,
      0x45,0x4e,0x1a,0xc9,0xaf,0xff,0x6b,0x18,0xa2,0xd3,0x1e,0x48,0xce,0x4c,0xfb,0xfb},
     SDO_EU_TARGET,SDO_EU_TARGET_BYTES,
     {0xc4,0xc8,0xdf,0xec,0x6e,0x89,0xfc,0x4e,0xc4,0xa3,0x68,0xe9,0x1b,0xfa,0xc2,0xa4,
      0xa2,0x00,0x9f,0x63,0x47,0x54,0xa3,0x8e,0x73,0xc1,0xd5,0x30,0x03,0xe3,0x1d,0x7a},NULL},
    {"T15116N","V1.000","U",UINT32_C(0x6a9b68b1),LT_EU_LAUNCHER_BYTES,
     {0xb1,0x94,0x80,0x18,0xc9,0xdf,0x00,0xe0,0x58,0x16,0x27,0x8f,0x49,0xa3,0x44,0x80,
      0xbb,0x38,0xe5,0x4c,0x0d,0xa8,0x53,0x54,0xbf,0x09,0x4b,0xbe,0x80,0x90,0xfb,0xc7},
     LT_US_TARGET,LT_US_TARGET_BYTES,
     {0xc2,0xd6,0xf8,0x1f,0xd8,0x16,0xf6,0x21,0xec,0xca,0xda,0x7a,0x99,0xa8,0xb3,0xa3,
      0xf7,0x8c,0x4f,0x41,0x08,0x76,0x20,0xfa,0xed,0xa9,0x54,0x5d,0xdb,0xc4,0x24,0x65},NULL},
};
const struct kui_native_direct_start *kui_native_direct_start_candidate(const struct kui_game_metadata *m) {
    if(!m || !m->ip_valid || !m->boot_valid || !m->native_gd || m->windows_ce ||
       strcmp(m->bootfile,"1ST_READ.BIN"))return NULL;
    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(!strcmp(m->product,rows[i].product) && !strcmp(m->version,rows[i].version) &&
           !strcmp(m->region,rows[i].region) && m->boot_bytes==rows[i].launcher_bytes)return &rows[i];
    return NULL;
}
bool kui_native_direct_start_launcher(const struct kui_native_direct_start *row,
    uint32_t ip_crc32,const uint8_t sha256[32]) {
    return row && sha256 && ip_crc32==row->ip_crc32 && !memcmp(sha256,row->launcher_sha256,32u);
}
bool kui_native_direct_start_target(const struct kui_native_direct_start *row,
    uint32_t bytes,const uint8_t sha256[32]) {
    return row && sha256 && bytes==row->target_bytes && !memcmp(sha256,row->target_sha256,32u);
}
