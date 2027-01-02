/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GENESIS_CARD_IO_H
#define KUI_GENESIS_CARD_IO_H
#include "../sd_reader.h"
#include "kui/retail_image.h"
/* The SD card beside the menu's reader, which owns it between our uses and
 * is asked first. Every function runs with interrupts masked. */
bool genesis_io_open(struct kui_loader_sd *);   /* false: in use, nothing sent */
bool genesis_io_close(void);                    /* false: the port is not as it was */
/* Consecutive card blocks; the image's 2048-byte sectors. Zero on success. */
int genesis_io_blocks(const struct kui_loader_sd *,uint32_t lba,uint32_t count,uint8_t *to);
int genesis_io_sectors(const struct kui_loader_sd *,const struct kui_retail_manifest *,
    uint32_t lba,uint32_t count,uint8_t *to);
#endif
