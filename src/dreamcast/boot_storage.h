/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOT_STORAGE_H
#define KUI_BOOT_STORAGE_H
#include <stdbool.h>
#include <stddef.h>

struct kui_media_ops;
bool kui_boot_read_open(unsigned transport, struct kui_media_ops *raw);
bool kui_sci2_boot_raw(struct kui_media_ops *raw);
bool kui_boot_sci_open(bool raw, struct kui_media_ops *out);
void kui_boot_sci_close(void);
bool kui_boot_verify_report(const char *path,const char *data,size_t bytes);
void kui_boot_config_read(bool reading);
bool kui_boot_reading_config(void);
bool kui_boot_storage_halted(void);
void kui_boot_storage_halt(void);

#endif
