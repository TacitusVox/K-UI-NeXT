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
#if KUI_BOOT5
#include "kui/boot_fault.h"
/* Boot disc 5: a session that only reads ends at its first failed read
 * and the card is started again; nothing but a lost port, a drive fault or
 * a writing session halts. docs/boot-disc-plan.md 2.5. */
bool kui_sci2_boot_retire(void);
/* Why the last open for reading on the card port failed: NO_DEVICE (nothing
 * answered), CARD_START (a card answered, now or before, and does not
 * start), OTHER_CARD, or HALTED. */
enum kui_boot_fault kui_boot_sci_open_fault(void);
/* How the last reading session on the card port ended: NONE (the same
 * card still answered and the port was handed back), READ, or HALTED. */
enum kui_boot_fault kui_boot_sci_end_fault(void);
/* Any port, after kui_boot_read_open() returned false. */
enum kui_boot_fault kui_boot_read_open_fault(void);
/* Ends a reading session on any port: NONE, READ or HALTED. */
enum kui_boot_fault kui_boot_read_close(void);
/* Lets the next open take another card. Refused once this run has opened
 * a card for writing. */
bool kui_boot_card_forget(void);
#endif

#endif
