/* SPDX-License-Identifier: GPL-3.0-only */
/* The launch map's decoder as the stage of a Windows CE module with the
 * 96-slot background map compiles it (KUI_RETAIL_ASYNC_SLOTS=96u), beside the
 * GUI's own copy in the launch preparation tests. Same source, other names. */
#define KUI_RETAIL_ASYNC_SLOTS 96u
#undef KUI_RETAIL_MANIFEST_CAPACITY
#define kui_retail_crc32 kui_map96_crc32
#define kui_retail_image_check kui_map96_image_check
#define kui_retail_image_check_validated kui_map96_image_check_validated
#define kui_retail_image_init kui_map96_image_init
#define kui_retail_image_read kui_map96_image_read
#define kui_retail_image_read_part kui_map96_image_read_part
#define kui_retail_manifest_decode kui_map96_manifest_decode
#define kui_retail_manifest_encode kui_map96_manifest_encode
#define kui_retail_manifest_validate kui_map96_manifest_validate
#define kui_retail_sector_header kui_map96_sector_header
#include "../src/core/retail_image.c"
