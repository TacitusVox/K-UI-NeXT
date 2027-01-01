/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_STREAM_REPORT_H
#define KUI_ARMADA_CE_STREAM_REPORT_H
/* KUI_CE_REPORT_SAVE (docs/wince-cdda-report-save-spec.md): a Windows CE CD
 * music module saves its report into 0:/KUI/SURVEY/STREAM.TXT, the survey
 * file of the regular games' readers (include/kui/toy_survey.h).
 *
 * The cold stage claims the file's first blank slot, writes the launch
 * record and leaves this seed in the bytes of the reserved pool between the
 * source bank and the controller's code, which nothing else uses. Windows
 * CE's memory ends below the pool. The controller writes only the two
 * sectors the seed names, once, after the game has ended, and only while
 * both still read back as that slot's blank text. */
#include <stddef.h>
#include <stdint.h>
#include "kui/armada_ce_stream_seed.h"

#define KUI_CE_REPORT_SEED_ADDRESS (KUI_ARMADA_CE_STREAM_CODE_BEGIN-64u)
#define KUI_CE_REPORT_SEED_P2 ((uintptr_t)(KUI_CE_REPORT_SEED_ADDRESS|0x20000000u))
#define KUI_CE_REPORT_MAGIC0 UINT32_C(0x5249554b) /* KUIR */
#define KUI_CE_REPORT_MAGIC1 UINT32_C(0x31304543) /* CE01 */
#define KUI_CE_REPORT_TEXT_BYTES 1024u
#define KUI_CE_REPORT_HEAD "K-UI WINCE CD MUSIC REPORT\nTEST "
#define KUI_CE_REPORT_TAIL "\nEND REPORT\n"

/* What the stage found; anything but READY names no sector. */
enum kui_ce_report_state {
    KUI_CE_REPORT_READY = 0, KUI_CE_REPORT_NO_FILE, KUI_CE_REPORT_FULL,
    KUI_CE_REPORT_BAD_FILE, KUI_CE_REPORT_CARD
};
struct kui_ce_report_seed {
    uint32_t magic[2],state,slot,lba[2],blank_crc[2];
    uint32_t high_capacity,blocks,partition_start,partition_end;
    uint32_t reserved[3],crc32;
};
_Static_assert(sizeof(struct kui_ce_report_seed)==64u && offsetof(struct kui_ce_report_seed,crc32)==60u,
               "report seed ABI");
_Static_assert(KUI_CE_REPORT_SEED_ADDRESS>=KUI_ARMADA_CE_STREAM_SOURCE_BEGIN+KUI_ARMADA_CE_STREAM_SOURCE_BYTES,
               "the seed lies past the source bank");

/* The music worker's visit, every 1 to 20 ms, with interrupts enabled. After
 * three seconds of both triggers with A, B, X and Y it does not return. */
void kui_ce_report_visit(uint32_t now_ms);
#if KUI_CE_REPORT_TICK
/* docs/wince-report-any-time.md: from every visit of the reader's bus, masked.
 * Puts the hold's look into Windows CE's timer interrupt once it can. */
void kui_ce_report_attend(void);
#endif
#endif
