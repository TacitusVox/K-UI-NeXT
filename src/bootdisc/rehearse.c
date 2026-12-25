/* SPDX-License-Identifier: GPL-3.0-only */
/* The rehearsal page's one borrowed routine (docs/boot-disc-plan.md 2.10):
 * the hand-over as disc version 4 makes it, with the library's arch_exec().
 * Nothing else in the boot programs may refer to that routine; the link
 * test holds this file to it. Reached from the rehearsal page only, which
 * the program shows only when today's disc started it from a card. */
#include "rehearse.h"
#include <arch/exec.h>

#if !KUI_BOOT5_TOOLS
void kui_boot_rehearse_exec(const void *image, uint32_t bytes) {
    arch_exec(image, bytes);
}
#endif
