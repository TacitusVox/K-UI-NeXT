/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOT_FAULT_H
#define KUI_BOOT_FAULT_H
/* Why boot disc 5 could not start a program from a card: one cause, by the
 * rule that found it. docs/boot-disc-plan.md 2.4 has the wording. */
enum kui_boot_fault {
    KUI_BOOT_FAULT_NONE,
    KUI_BOOT_FAULT_STOPPED,     /* the person pressed a button */
    KUI_BOOT_FAULT_NO_DEVICE,   /* nothing answered on the port */
    KUI_BOOT_FAULT_CARD_START,  /* a card answered and could not be started */
    KUI_BOOT_FAULT_OTHER_CARD,  /* not the card this program began with */
    KUI_BOOT_FAULT_LAYOUT_UNSUPPORTED,
    KUI_BOOT_FAULT_LAYOUT_AMBIGUOUS,
    KUI_BOOT_FAULT_LAYOUT_INVALID,
    KUI_BOOT_FAULT_NO_FILESYSTEM,
    KUI_BOOT_FAULT_FILE_MISSING,
    KUI_BOOT_FAULT_READ,        /* the card stopped answering or sent bad blocks */
    KUI_BOOT_FAULT_CHECKSUM,    /* read without a fault, and its checksum is wrong */
    KUI_BOOT_FAULT_NOT_KUI,     /* no program package of this project */
    KUI_BOOT_FAULT_TOO_BIG,
    KUI_BOOT_FAULT_NO_RECORD,   /* a program this disc cannot tell its port */
    KUI_BOOT_FAULT_BOOT_PROGRAM,/* a boot program where K-UI belongs */
    KUI_BOOT_FAULT_WRONG_ROLE,  /* K-UI, or the other boot program, where a boot program belongs */
    KUI_BOOT_FAULT_MEMORY,
    KUI_BOOT_FAULT_ADDRESS,     /* loaded where it cannot be handed over from */
    KUI_BOOT_FAULT_HALTED,      /* port, drive or a writing session: power off */
    KUI_BOOT_FAULT_DISC,        /* the disc in the drive did not give the program */
    KUI_BOOT_FAULT_COUNT
};
#endif
