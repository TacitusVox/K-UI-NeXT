/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_ORIGIN_H
#define KUI_BOOTDISC_ORIGIN_H
#include "kui/boot_origin.h"
/* What this program was told when it was loaded; "none" for the CD's
 * starter, version 4's disc, and a record that does not add up. */
void kui_boot_origin_take(struct kui_boot_origin *out);
#endif
