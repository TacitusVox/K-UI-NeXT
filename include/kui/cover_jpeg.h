/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_COVER_JPEG_H
#define KUI_COVER_JPEG_H
#include "kui/cover_png_rows.h"
#include "kui/cover_image.h"

/* Large baseline JPEGs use a reduced IDCT and block reads. Small legal
 * JPEGs ask for the normal stb path, including progressive thumbnails. */
enum kui_cover_rows_result kui_cover_jpeg_scaled(FIL *source,uint16_t *planes,bool small,
                                                  kui_cancel_fn cancel);
/* Manual spreads can use RGB565 (two bytes per pixel). Other pages keep
 * the standard RGB/RGBA decoder, and only a baseline page it has no memory
 * for comes out as RGB565 too. Release either output with kui_cover_image_free. */
enum kui_cover_image_status kui_manual_jpeg_decode(const uint8_t *data,size_t size,
    uint8_t **pixels,unsigned *width,unsigned *height,unsigned *channels);
#endif
