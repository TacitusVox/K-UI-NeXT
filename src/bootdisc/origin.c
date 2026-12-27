/* SPDX-License-Identifier: GPL-3.0-only */
/* This program's own origin record: built blank, filled in by whichever
 * program loaded this one. Kept apart from every reader of it, so that the
 * compiler cannot take the built values for the values at run time. */
#include "origin.h"

#ifndef KUI_BOOT5_TOOLS
#define KUI_BOOT5_TOOLS 0
#endif
#define OWN_ROLE (KUI_BOOT5_TOOLS ? KUI_BOOT_ROLE_TOOLS : KUI_BOOT_ROLE_DISC)

volatile struct kui_boot_origin kui_boot_origin_record
    __attribute__((used, aligned(4))) = KUI_BOOT_ORIGIN_INITIALIZER(OWN_ROLE);

void kui_boot_origin_take(struct kui_boot_origin *out) {
    uint32_t words[KUI_BOOT_ORIGIN_WORDS];
    const volatile uint32_t *record = (const volatile uint32_t *)&kui_boot_origin_record;
    for(unsigned i = 0; i < KUI_BOOT_ORIGIN_WORDS; i++) words[i] = record[i];
    /* Written out word by word: a second blank record in the file would
     * make this program look like no boot program at all. */
    uint32_t none[KUI_BOOT_ORIGIN_WORDS] = {0};
    none[0] = KUI_BOOT_ORIGIN_MAGIC1; none[1] = KUI_BOOT_ORIGIN_MAGIC2; none[2] = KUI_BOOT_ORIGIN_VERSION; none[3] = OWN_ROLE;
    none[12] = kui_boot_origin_check(none);
    for(unsigned i = 0; i < KUI_BOOT_ORIGIN_WORDS; i++) ((uint32_t *)(void *)out)[i] = none[i];
    /* A record that does not add up says nothing: started by nobody known. */
    if(!kui_boot_origin_valid(words) || words[3] != out->role || words[4] > KUI_BOOT_ORIGIN_MENU ||
       words[5] >= KUI_BOOT_REQUEST_COUNT || words[6] > KUI_BOOT_PACK_FILE || words[7] > KUI_BOOT_TARGET_TEST) return;
    out->origin = words[4]; out->request = words[5]; out->pack = words[6]; out->target = words[7];
    out->buttons = words[8]; out->log_address = words[9]; out->log_bytes = words[10]; out->log_crc = words[11];
    out->check = words[12];
}
